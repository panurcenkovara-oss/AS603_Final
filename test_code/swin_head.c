//////////////////////////////////////////////////////////////////////////////////
// AS603                                                                        //
// SWIN HEAD IN C, Q16.16 Quantization                                          //
//////////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by Smart Energy-Efficient Design Lab. (SEED), KAIST       //
// All rights reserved.                                                         //
//                                                                              //
//                            Written by Seokhyun Jung    (jsh8186@kaist.ac.kr) //
//                                       Minyoung Choi    (myconejo@kaist.ac.kr)//
//                                       JeongSeop Park   (eddie020@kaist.ac.kr)//
//                            Supervised by Wanyeong Jung (wanyeong@kaist.ac.kr)//
//////////////////////////////////////////////////////////////////////////////////


#include <stddef.h>

#include "swin_weights.h"
#include "prelogit.h"
#include "arena.h"
#include "result.h"
// #include "label.h"

#ifdef RISCV
#else
#include "stdio.h"
#endif


// =================== MEMORY FUNCTIONS ============================================= (BEGIN)
// memcpy for int32_t
static inline void i32_memcpy(int32_t* __restrict d, const int32_t* __restrict s, size_t n){for(size_t i=0;i<n;++i) d[i]=s[i];}

// memset for int32_t
static inline void i32_memset_zero(int32_t* d, size_t n){ for(size_t i=0;i<n;++i) d[i]=0; }
// =================== MEMORY FUNCTIONS ============================================= (END)



// =================== STATIC MEMORY ================================================ (BEGIN)
/* DEFINE */
// Arena: simple bump allocator within g_work_int32
typedef struct {
    int32_t* base;
    uint32_t  cap;   // in int32_t units
    uint32_t  cur;   // bump index
} Arena;

// ArenaMark: position in arena to release to
typedef uint32_t ArenaMark;


/* METHODS */
// Initialize arena (analogous to malloc)
static inline void arena_init(Arena* A) { A->base = g_work_int32; A->cap = WORK_INT32_CAP; A->cur = 0; }

// Reset arena (analogous to free all)
static inline void arena_reset(Arena* A) { A->cur = 0; }

// Allocate n int32_t from arena (analogous to malloc(n*sizeof(int32_t)))
static inline int32_t* i32_arena_alloc(Arena* A, uint32_t n, int zero) {
    int32_t* p = A->base + A->cur;
    A->cur += n;
    if (zero) i32_memset_zero(p, n);
    return p;
}

// Mark current position in arena (for later release)
static inline ArenaMark arena_mark(Arena* A){ return A->cur; }

// Release to mark (analogous to free to mark)
static inline void arena_release(Arena* A, ArenaMark m){ if (m <= A->cap) A->cur = m; }
// =================== STATIC MEMORY ================================================ (END)



// =================== HELPER ======================================================= (BEGIN)
/* 32-bit Helpers */
// Q16.16 -> Q0.32 reciprocal (s>0)
static inline int32_t q16_posinv(int32_t s){
    if (s <= 0) return INT32_MAX;          
    uint32_t den = (uint32_t)s;            
    uint32_t q   = 0;                      
    uint32_t r   = 1;                      
    uint32_t hi  = 0;                      
    for (int i = 0; i < 32; ++i) {
        uint32_t carry = r >> 31;          
        r <<= 1;
        hi = carry;
        if (hi || r >= den) {
            uint32_t r_before = r;
            r = r - den;                    
            if (hi && r_before < den) hi = 0;
            q = (q << 1) | 1u;              
        } else {
            q = (q << 1);                   
        }
    }
    if (q > (uint32_t)INT32_MAX) q = (uint32_t)INT32_MAX;
    return (int32_t)q;
}

// saturating add (32-bit)
static inline int32_t q16_add(int32_t a, int32_t b){
    if (b > 0 && a > INT32_MAX - b) return INT32_MAX;
    if (b < 0 && a < INT32_MIN - b) return INT32_MIN;
    return a + b;
}

// 32x32->64 multiply, return parts (no int64)
static inline void q16_mul_to_q32(int32_t a, int32_t b, uint32_t* lo, int32_t* hi){
    int32_t  ah = a >> 16;                 // sign-extended
    uint32_t al = (uint32_t)a & 0xFFFFu;   // 0..65535
    int32_t  bh = b >> 16;
    uint32_t bl = (uint32_t)b & 0xFFFFu;

    // s64p p; p.hi = ah * bh; p.lo = 0;
    *lo = 0;
    *hi = ah * bh;

    // add (ah*bl)<<16
    {
        int32_t  m  = ah * (int32_t)bl;       // signed
        uint32_t u16 = ((uint32_t)m) << 16;   // low 16 bits of that shift
        uint32_t old = *lo; 
        *lo += u16;      // add low part
        if (*lo < old) *hi += 1;              // carry
        *hi += (m >> 16);                     // add high part (arith)
    }
    // add (bh*al)<<16
    {
        int32_t  m  = bh * (int32_t)al;
        uint32_t u16 = ((uint32_t)m) << 16;
        uint32_t old = *lo; 
        *lo += u16;
        if (*lo < old) *hi += 1;
        *hi += (m >> 16);
    }
    // add (al*bl)
    {
        uint32_t u = (uint32_t)al * (uint32_t)bl;  // 16x16->32
        uint32_t old = *lo; 
        *lo += u;
        if (*lo < old) *hi += 1;
    }
}

// Convert q32 to q16
static inline int32_t q32_to_q16(uint32_t* lo, int32_t* hi) {
    if (*hi >= 0) {
        uint32_t old = *lo; 
        *lo += 0x8000u;
        if (*lo < old) *hi += 1;
    } else {
        uint32_t old = *lo; 
        *lo -= 0x8000u;
        if (old < 0x8000u) *hi -= 1;
    }
    // saturation check for >>16
    if (*hi >  (int32_t)0x00007FFF) return INT32_MAX;
    if (*hi <  (int32_t)0xFFFF8000u) return INT32_MIN;

    uint32_t u = ((uint32_t)*hi << 16) | (*lo >> 16);
    return (int32_t)u;
}

// Q16 multiplication & division & addition
static inline int32_t q16_mul(int32_t a, int32_t b){
    uint32_t    lo; 
    int32_t     hi;
    q16_mul_to_q32(a, b, &lo, &hi);
    return q32_to_q16(&lo, &hi);
}

static inline int32_t q16_int_div(int32_t x, int d) {
    int neg = (x < 0);
    int32_t val = neg ? -x : x;

    int32_t q = 0;
    int32_t r = val;

    while (r >= d) {
        r -= d;
        q++;
    }

    if (r * 2 >= d) q++;

    return neg ? -q : q;
}

static inline int int_div(int a, int b) {
    int q = 0;
    while (a >= b) { a -= b; q++; }
    return q;
}

/* Activation and Softmax */
// exp(x) approximation in Q16.16
static inline int32_t q16_exp(int32_t x_q16) {
    // y = x / ln2  (Q16.16)
    int32_t y_q16 = q16_mul(x_q16, INV_LN2_Q16);

    // y = i + f,  i = floor(y),  f in [0,1)
    int32_t i = (y_q16 >> 16);
    int32_t f = y_q16 - (i << 16);  // 0 <= f < 2^16

    // approximate 2^f using 3rd degree polynomial (Horner) (Q16)
    int32_t p = EXP_C3_Q16;
    p = q16_mul(p, f);   p = q16_add(p, EXP_C2_Q16);
    p = q16_mul(p, f);   p = q16_add(p, EXP_C1_Q16);
    p = q16_mul(p, f);   p = q16_add(p, EXP_C0_Q16);   // p ≈ 2^f (Q16)

    // result = p * 2^i
    if (i >= 0) {
        if (i >= 31) return INT32_MAX;
        if (p > (INT32_MAX >> i)) return INT32_MAX;
        if (p < (INT32_MIN >> i)) return INT32_MIN; // p는 양수지만 안전망
        return (p << i);
    } else {
        int s = -i;
        if (s >= 31) return 0;
        return (p >> s);
    }
}

// In-place Softmax
static void q16_softmax(int32_t* x, int n){
    int32_t m = INT32_MIN;
    for (int i=0;i<n;++i) if (x[i] > m) m = x[i];

    uint32_t sum = 0; 
    for (int i=0;i<n;++i){
        int32_t z = x[i] - m;       
        int32_t e = q16_exp(z); 
        x[i] = e;
        sum += (uint32_t)e;
    }
    if (sum == 0){
        int32_t u = q16_int_div(ONE_Q16, n);//int32_t u = (int32_t)(ONE_Q16 / n);
        for (int i=0;i<n;++i) x[i] = u;
        return;
    }
    int32_t inv = q16_posinv((int32_t)sum); // Q16
    for (int i=0;i<n;++i) x[i] = q16_mul(x[i], inv);
}

/* Q32, 16 Advanced Operations */
static inline uint32_t q32_int_div(uint32_t hi, uint32_t lo, uint32_t den){
    if (den == 0u) return 0u; 

    uint32_t q = 0;
    uint32_t rem = hi;     
    uint32_t rem_hi = 0;  

    for (int i = 31; i >= 0; --i){
        uint32_t new_rem_hi = (rem >> 31) & 1u;
        rem = (rem << 1) | ((lo >> i) & 1u);
        rem_hi = new_rem_hi;

        if (rem_hi || rem >= den){
            uint32_t old = rem;
            rem -= den;
            if (old < den){
                rem_hi = 0;
            }
            q |= (1u << i);
        }
    }
    return q;
}

// Compare 64-bit values (hi:lo pairs)
static inline int q32_ge(uint32_t a_hi, uint32_t a_lo,
                         uint32_t b_hi, uint32_t b_lo){
    if (a_hi != b_hi) return a_hi > b_hi;
    return a_lo >= b_lo;
}

// Subtract 64-bit values (hi:lo pairs)
static inline void q32_sub(uint32_t a_hi, uint32_t a_lo,
                           uint32_t b_hi, uint32_t b_lo,
                           uint32_t* r_hi, uint32_t* r_lo){
    uint32_t lo = a_lo - b_lo;
    uint32_t borrow = (a_lo < b_lo);
    uint32_t hi = a_hi - b_hi - borrow;
    *r_hi = hi; *r_lo = lo;
}

// Add 64-bit values (hi:lo pairs)
static inline void q32_add(uint32_t a_hi, uint32_t a_lo,
                           uint32_t b_hi, uint32_t b_lo,
                           uint32_t* r_hi, uint32_t* r_lo){
    uint32_t lo = a_lo + b_lo;
    uint32_t carry = (lo < a_lo);
    uint32_t hi = a_hi + b_hi + carry;
    *r_hi = hi; *r_lo = lo;
}

// Absolute value of int32 as uint32 magnitude
static inline uint32_t q16_abs_as_u32(int32_t a){
    if (a >= 0) return (uint32_t)a;
    return (~(uint32_t)a) + 1u;
}

// EXACT Square int32 to uint64 (hi:lo parts)
static inline void q16_square_to_q32(int32_t a, uint32_t* hi, uint32_t* lo){
    uint32_t ua = q16_abs_as_u32(a);

    uint32_t a0 = ua & 0xFFFFu, a1 = ua >> 16;

    uint32_t p0 = a0 * a0;          // 32b
    uint32_t p1 = a0 * a1;          // 32b
    uint32_t p3 = a1 * a1;          // 32b

    uint32_t lo_tmp = p0 + (p1 << 16);
    uint32_t c1 = (lo_tmp < p0);
    lo_tmp += (p1 << 16);           // p2 == p1
    uint32_t c2 = (lo_tmp < (p1 << 16));

    uint32_t hi_tmp = p3 + (p1 >> 16) + (p1 >> 16) + c1 + c2;

    *hi = hi_tmp;
    *lo = lo_tmp;
}

// Compute sum of squares of int32 array (exact, no overflow if n<=2M)
static inline void get_q32_s2(const int32_t* x, int n,
                           uint32_t* s2_hi, uint32_t* s2_lo)
{
    uint32_t hi = 0, lo = 0;
    for (int i = 0; i < n; ++i){
        uint32_t p_hi, p_lo;
        q16_square_to_q32(x[i], &p_hi, &p_lo); 
        q32_add(hi, lo, p_hi, p_lo, &hi, &lo);
    }
    *s2_hi = hi; *s2_lo = lo;
}

// Compute integer square root of a 64-bit value given as hi:lo (Q32.32)
static inline uint32_t q32_sqrt(uint32_t hi, uint32_t lo) {
    uint32_t res_hi = 0, res_lo = 0;
    uint32_t bit_hi = 0x40000000, bit_lo = 0;  // bit = 1 << 62
    uint32_t a_hi = hi, a_lo = lo;
    
    while (bit_hi > a_hi || (bit_hi == a_hi && bit_lo > a_lo)) {
        bit_lo = (bit_hi << 30) | (bit_lo >> 2);
        bit_hi >>= 2;
    }
    
    while (bit_hi || bit_lo) {
        uint32_t temp_hi = res_hi + bit_hi;
        uint32_t temp_lo = res_lo + bit_lo;
        if (temp_lo < res_lo) temp_hi++; // Handle carry
        
        if (a_hi > temp_hi || (a_hi == temp_hi && a_lo >= temp_lo)) {
            if (a_lo < temp_lo) {
                a_hi--;
                a_lo = a_lo - temp_lo;
            } else {
                a_lo -= temp_lo;
            }
            a_hi -= temp_hi;
            
            uint32_t shifted_res_lo = (res_hi << 31) | (res_lo >> 1);
            uint32_t shifted_res_hi = res_hi >> 1;
            
            res_lo = shifted_res_lo + bit_lo;
            res_hi = shifted_res_hi + bit_hi;
            if (res_lo < shifted_res_lo) res_hi++; 
        } else {
            res_lo = (res_hi << 31) | (res_lo >> 1);
            res_hi >>= 1;
        }
        
        // bit >>= 2
        bit_lo = (bit_hi << 30) | (bit_lo >> 2);
        bit_hi >>= 2;
    }
    
    return res_lo;
}

// Add eps (in Q16) to a Q32.32 value (hi:lo parts)
static inline void q32_q16_add_eps(uint32_t var_hi, uint32_t var_lo,
                                        int32_t eps_q16,
                                        uint32_t* sum_hi, uint32_t* sum_lo)
{
    uint32_t add_lo = ((uint32_t)eps_q16) << 16;  // lower 16 bits of eps_q16
    uint32_t add_hi = ((uint32_t)eps_q16) >> 16;  // upper bits of eps_q16

    uint32_t lo = var_lo + add_lo;
    uint32_t carry = (lo < var_lo);               // carry
    uint32_t hi = var_hi + add_hi + carry;

    *sum_lo = lo;
    *sum_hi = hi;
}

// Add 32-bit value to 64-bit value (hi:lo parts)
static inline void q32_add_lo(uint32_t* hi, uint32_t* lo, uint32_t add){
    uint32_t old = *lo;
    *lo = old + add;
    if (*lo < old) *hi += 1u;  // carry
}

// Compare (rem_hi:rem) >= den
static inline int rem_ge_den(uint32_t rem_hi, uint32_t rem, uint32_t den){
    return rem_hi || (rem >= den);
}

// Subtract den from (rem_hi:rem), rem_hi is 0 or 1
static inline void rem_sub_den(uint32_t* rem_hi, uint32_t* rem, uint32_t den){
    // if (rem_hi:rem) >= den, then (rem_hi:rem) -= den
    uint32_t old = *rem;
    *rem -= den;
    if (old < den){
        // borrow from high bit (assume rem_hi==1)
        *rem_hi = 0;
    }
}

// Divide 64-bit (in_hi:in_lo) by 32-bit den, return quotient in (q_hi:q_lo)
// Rules: no int64, % and / operators.
static inline void q32_int_div_to_q32(uint32_t in_hi, uint32_t in_lo, uint32_t den,
                                        uint32_t* q_hi, uint32_t* q_lo)
{
    uint32_t rem_hi = 0;
    uint32_t rem    = 0;
    uint32_t qh = 0, ql = 0;

    // Get q_hi from upper 32 bits (in_hi)
    for (int i = 31; i >= 0; --i){
        uint32_t new_rem_hi = (rem >> 31) & 1u;
        rem = (rem << 1) | ((in_hi >> i) & 1u);
        rem_hi = (rem_hi << 1) | new_rem_hi;  
        rem_hi &= 1u;

        if (rem_ge_den(rem_hi, rem, den)){
            rem_sub_den(&rem_hi, &rem, den);
            qh |= (1u << i);
        }
    }

    // Get q_lo from lower 32 bits (in_lo)
    for (int i = 31; i >= 0; --i){
        uint32_t new_rem_hi = (rem >> 31) & 1u;
        rem = (rem << 1) | ((in_lo >> i) & 1u);
        rem_hi = (rem_hi << 1) | new_rem_hi;
        rem_hi &= 1u;

        if (rem_ge_den(rem_hi, rem, den)){
            rem_sub_den(&rem_hi, &rem, den);
            ql |= (1u << i);
        }
    }

    *q_hi = qh;
    *q_lo = ql;
}

// Get ex2 = round(s2/n) from s2 (hi:lo parts), no int64
static inline void get_q32_ex2(uint32_t s2_hi, uint32_t s2_lo, uint32_t n,
                                              uint32_t* ex2_hi, uint32_t* ex2_lo)
{
    // 1) s2 + n/2  → (hi:lo)
    uint32_t hi = s2_hi, lo = s2_lo;
    q32_add_lo(&hi, &lo, (n >> 1));

    // 2) (hi:lo) / n  → ex2_hi:ex2_lo
    q32_int_div_to_q32(hi, lo, n, ex2_hi, ex2_lo);
}

// Saturating subtraction (32-bit)
static inline int32_t q16_sat_sub(int32_t a, int32_t b){
    int32_t r = a - b;
    // note: check overflow
    if (((a ^ b) & (a ^ r)) < 0){
        return (a < b) ? INT32_MIN : INT32_MAX;
    }
    return r;
}

// Round (s_hi:s_lo) / n to nearest int32, no int64
static inline int32_t q32_int_div_to_q16(int32_t s_hi, uint32_t s_lo, uint32_t n){
    if (n == 0u) return 0;

    // sign
    int neg = (s_hi < 0);

    // magnitude |s| as (a_hi:a_lo)
    uint32_t a_hi, a_lo;
    if (!neg){
        a_hi = (uint32_t)s_hi;
        a_lo = s_lo;
    } else {
        // two's complement
        a_lo = ~s_lo + 1u;
        a_hi = ~((uint32_t)s_hi) + (a_lo == 0u ? 1u : 0u);
    }

    // |s| + n/2  (for rounding)
    uint32_t add = n >> 1;         // n/2
    uint32_t old = a_lo;
    a_lo += add;
    uint32_t carry = (a_lo < old);
    a_hi += carry;

    // q = |s|/n
    uint32_t q = q32_int_div(a_hi, a_lo, n);

    // apply sign
    return neg ? -(int32_t)q : (int32_t)q;
}

/* Layer Normalization */
// LayerNorm in-place for int32 array x of length n
static void q16_layer_norm(int32_t* x, int n,
                               const int32_t* gamma,
                               const int32_t* beta,
                               int32_t eps_q16)
{
    // step 1: mean
    int32_t s_hi = 0;
    uint32_t s_lo = 0;

    for (int i = 0; i < n; ++i) {
        int32_t v = x[i];
        uint32_t old_lo = s_lo;
        s_lo += (uint32_t)v;

        // pos v lo overflow → carry +1
        if (v >= 0 && s_lo < old_lo) {
            s_hi += 1;
        }
        // neg v lo underflow → borrow -1
        if (v < 0 && s_lo > old_lo) {
            s_hi -= 1;
        }
    }

    int32_t mu = q32_int_div_to_q16(s_hi, s_lo, (uint32_t)n);

    // step 2: var
    uint32_t s2_hi, s2_lo;
    get_q32_s2(x, n, &s2_hi, &s2_lo);

    uint32_t ex2_hi, ex2_lo;
    get_q32_ex2(s2_hi, s2_lo, (uint32_t)n, &ex2_hi, &ex2_lo);

    uint32_t mu2_hi, mu2_lo;
    q16_square_to_q32(mu, &mu2_hi, &mu2_lo);    

    uint32_t var_hi, var_lo;
    if (q32_ge(ex2_hi, ex2_lo, mu2_hi, mu2_lo)) {q32_sub(ex2_hi, ex2_lo, mu2_hi, mu2_lo, &var_hi, &var_lo);} 
    else {var_hi = 0u; var_lo = 0u;}

    // step 3: stdev  
    uint32_t sum_hi, sum_lo;
    q32_q16_add_eps(var_hi, var_lo, eps_q16, &sum_hi, &sum_lo);

    uint32_t std_q16 = q32_sqrt(sum_hi, sum_lo);
    if ((int32_t)std_q16 <= 0) std_q16 = 1;  
    int32_t inv_std_q16 = q16_posinv((int32_t)std_q16);

    // step 4: scale & shift
    for (int i = 0; i < n; ++i) {
        int32_t d = q16_sat_sub(x[i], mu);
        int32_t h = q16_mul(d, inv_std_q16);
        int32_t y = q16_mul(h, gamma[i]);
        x[i] =      q16_add(y, beta[i]);
    }

}

// C = A*B, A[M,K], B[K,N], C[M,N], row-major, Q16
static void q16_gemm_rowmajor(const int32_t* A, const int32_t* B, int32_t* C, int M, int K, int N){
    for (int i=0;i<M;++i){
        for (int j=0;j<N;++j){
            int32_t acc = 0; // Q16
            const int32_t* a = A + i*K;
            const int32_t* b = B + j;
            for (int k=0;k<K;++k){
                int32_t t = q16_mul(a[k], b[k*N]); // Q16
                acc = q16_add(acc, t);
            }
            C[i*N + j] = acc;
        }
    }
}

// C = A*B, A[M,K], B[K,N], C[M,N], B is column-major, Q16
static void q16_add_bias(int32_t* y, const int32_t* b, int M, int N){
    for(int i=0;i<M;++i) for(int j=0;j<N;++j) y[i*N+j] = q16_add(y[i*N+j], b[j]);
}

// =================== HELPER ======================================================= (END)



// =================== SWIN TRANSFORMER ============================================= (BEGIN)
// -------------- Model dims (Swin-Tiny 224) ---------------
// Stage dims: C=[96,192,384,768], windows=7, patch4x4 stride4
#define NUM_CLASSES 1000

// Swin Full Forward Pass
static void forward_swin_head(Arena* A,
    const int32_t prelogit[37632],
    int32_t* logits_out)
{
    int H = 7, W = 7;   // shape of last Swin output
    const int C = 768;
    int prelogit_size = H * W * C;

    // calloc X with size sizeof(int32_t) * size_prelogit
    int32_t* X = i32_arena_alloc(A, (uint32_t)(prelogit_size), 1);
    i32_memcpy(X, prelogit, prelogit_size);

    // Final LN & Pool
    const int TTOK = H * W;  
    for (int t = 0; t < TTOK; ++t)
        q16_layer_norm(X + (size_t)t * 768, 768, final_ln_g, final_ln_b, EPS_Q16);

    int32_t acc[768]; for (int i=0;i<768;++i) acc[i]=0;

    // Sum for avg pooling
    for (int t=0; t<TTOK; ++t){
        const int32_t* xt = X + (size_t)t * 768;
        for (int c=0;c<768;++c) acc[c] = q16_add(acc[c], xt[c]);
    }
    
    int32_t* cls = i32_arena_alloc(A, 768, 0);
    
    // Div for avg pooling
    for (int c = 0; c < 768; ++c) {
        cls[c] = q16_int_div(acc[c], TTOK);
    }

    // final head cls
    q16_gemm_rowmajor(cls, head_w, logits_out, 1, 768, NUM_CLASSES);
    for (int i = 0; i < NUM_CLASSES; ++i)
        logits_out[i] = q16_add(logits_out[i], head_b[i]);

    // Softmax to get probabilities 
    q16_softmax(logits_out, NUM_CLASSES);
}

// =================== SWIN TRANSFORMER ============================================= (END)



// =================== INFERENCE ROUTINE ============================================ (BEGIN)
static int get_pred(const int32_t* logits) {
    // argmax
    int best_i = 0;
    int32_t best_v = logits[0];
    for (int i = 1; i < NUM_CLASSES; ++i) {
        if (logits[i] > best_v) { best_v = logits[i]; best_i = i; }
    }
    #ifdef RISCV
    #else
    printf(" * Idx: [%d] \n", best_i);
    #endif

    return best_i;
}

#ifdef RISCV
#define SIM_FINISH_ADDR (*(volatile int*)0x203FFFF0)
#endif

// Main inference entry point
int main(void){
    
    // working memory
    Arena A;
    arena_init(&A);
    
    // grading procedure
    const int32_t* prelogits[] = { prelogit_0, prelogit_1, prelogit_2, prelogit_3, prelogit_4, prelogit_5, prelogit_6, prelogit_7, prelogit_8, prelogit_9 };
    
    const int n_labels = 10;
    
    int32_t logits[NUM_CLASSES];
    for (int i = 0; i < n_labels; i++) {
        forward_swin_head(&A, prelogits[i], logits);
        result[i] = get_pred(logits);
    }
    #ifdef RISCV
    SIM_FINISH_ADDR = 1;
    while(1)
    #endif
    
    return 0;
}
// =================== INFERENCE ROUTINE ============================================ (END)