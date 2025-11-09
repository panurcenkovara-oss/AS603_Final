//////////////////////////////////////////////////////////////////////////////////
// AS603                                                                        //
// SWIN TINY IN C, Q16.16 Quantization                                          //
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
#include "arena.h"
#include "result.h"
// #include "label.h"

#ifdef RISCV
#else
#include "stdio.h"
#include <stdlib.h>
#include "string.h"
#endif

#include <time.h>

int COUNTS1[8] = {0, 0, 0, 0, 0, 0, 0, 0};
int COUNTS2[8] = {0, 0, 0, 0, 0, 0, 0, 0};
int COUNTS3[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int COUNTS4[4] = {0, 0, 0, 0};

double TIME1[8] = {0, 0, 0, 0, 0, 0, 0, 0};
double TIME2[8] = {0, 0, 0, 0, 0, 0, 0, 0};
double TIME3[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
double TIME4[4] = {0, 0, 0, 0};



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
    COUNTS1[0] += 1;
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

// 32-bit integer sqrt: floor(sqrt(a))
static inline uint32_t q16_sqrt(uint32_t a){
    COUNTS1[1] += 1;
    uint32_t res = 0, bit = 1u << 30;
    while (bit > a) bit >>= 2;
    while (bit){
        if (a >= res + bit){ a -= res + bit; res = (res >> 1) + bit; }
        else                res >>= 1;
        bit >>= 2;
    }
    return res;
}

// saturating add (32-bit)
static inline int32_t q16_add(int32_t a, int32_t b){
    COUNTS1[2] += 1;
    if (b > 0 && a > INT32_MAX - b) return INT32_MAX;
    if (b < 0 && a < INT32_MIN - b) return INT32_MIN;
    return a + b;
}

// 32x32->64 multiply, return parts (no int64)
static inline void q16_mul_to_q32(int32_t a, int32_t b, uint32_t* lo, int32_t* hi){
    COUNTS1[3] += 1;
    int32_t  ah = a >> 16;                 // sign-extended
    uint32_t al = (uint32_t)a & 0xFFFFu;   // 0..65535
    int32_t  bh = b >> 16;
    uint32_t bl = (uint32_t)b & 0xFFFFu;

    // s64p p; p.hi = ah * bh; p.lo = 0;
    *lo = 0;
    *hi = ah * bh;

    // add (ah*bl)<<16
    {
        int32_t  m  = ah * (int32_t)bl;        // signed
        uint32_t u16 = ((uint32_t)m) << 16;    // low 16 bits of that shift
        uint32_t old = *lo; 
        *lo += u16;      // add low part
        if (*lo < old) *hi += 1;             // carry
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
    COUNTS1[4] += 1;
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
    COUNTS2[0] += 1;
    uint32_t    lo; 
    int32_t     hi;
    q16_mul_to_q32(a, b, &lo, &hi);
    return q32_to_q16(&lo, &hi);
}

static inline int32_t q16_int_div(int32_t x, int d) {
    COUNTS1[5] += 1;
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

static inline int q16_mod(int x, int m) {
    COUNTS1[6] += 1;
    if (m <= 0) return 0;

    while (x >= m) x -= m;
    while (x <  0) x += m;
    return x;
}

static inline int int_div(int a, int b) {
    COUNTS1[7] += 1;
    int q = 0;
    while (a >= b) { a -= b; q++; }
    return q;
}

/* Activation and Softmax */
// exp(x) approximation in Q16.16
static inline int32_t q16_exp(int32_t x_q16) {
    COUNTS2[1] += 1;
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

// Sigmoid 
static inline int32_t q16_sigmoid(int32_t x_q16){
    COUNTS2[2] += 1;
    int32_t en =    q16_exp(-x_q16);            // e^{-x} in Q16
    int32_t denom = q16_add(ONE_Q16, en);       // 1 + e^{-x}  (Q16, saturating add)
    int32_t inv =   q16_posinv(denom);          // 1/(1+e^{-x}) in Q16

    return inv;                                 // Q16
}

// GELU (exact)
static inline int32_t gelu_exact_q16_mixed(int32_t qx){
    COUNTS2[3] += 1;
    const int32_t K_1p702_Q16 = 111542;         // ≈ 1.702 in Q16.16
    int32_t s =     q16_mul(K_1p702_Q16, qx);   // s = 1.702 * x (Q16)
    int32_t sig =   q16_sigmoid(s);             // σ(s) in Q16

    return q16_mul(qx, sig);                    // x * σ(s) in Q16
}

// In-place Softmax
static void q16_softmax(int32_t* x, int n){
    COUNTS2[4] += 1;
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
    COUNTS3[0] += 1;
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

// Get high & low parts of 32x32 -> 64bit
static inline void q32_mul_to_q64(int32_t a, int32_t b,
                                  uint32_t *hi, uint32_t *lo)
{
    COUNTS3[1] += 1;
    uint32_t ua = (uint32_t)a, ub = (uint32_t)b;

    uint32_t a0 = ua & 0xFFFFu, a1 = ua >> 16;
    uint32_t b0 = ub & 0xFFFFu, b1 = ub >> 16;

    uint32_t p0 = a0 * b0;
    uint32_t p1 = a0 * b1;
    uint32_t p2 = a1 * b0;
    uint32_t p3 = a1 * b1;

    uint32_t lo_tmp = p0 + (p1 << 16);
    uint32_t c1 = (lo_tmp < p0);
    lo_tmp += (p2 << 16);
    uint32_t c2 = (lo_tmp < (p2 << 16));

    uint32_t hi_tmp = p3 + (p1 >> 16) + (p2 >> 16) + c1 + c2;

    *hi = hi_tmp;
    *lo = lo_tmp;
}

// Compare 64-bit values (hi:lo pairs)
static inline int q32_ge(uint32_t a_hi, uint32_t a_lo,
                         uint32_t b_hi, uint32_t b_lo){
    COUNTS3[2] += 1;
    if (a_hi != b_hi) return a_hi > b_hi;
    return a_lo >= b_lo;
}

// Subtract 64-bit values (hi:lo pairs)
static inline void q32_sub(uint32_t a_hi, uint32_t a_lo,
                           uint32_t b_hi, uint32_t b_lo,
                           uint32_t* r_hi, uint32_t* r_lo)
{
    COUNTS3[3] += 1;
    uint32_t lo = a_lo - b_lo;
    uint32_t borrow = (a_lo < b_lo);
    uint32_t hi = a_hi - b_hi - borrow;
    *r_hi = hi; *r_lo = lo;
}

// Add 64-bit values (hi:lo pairs)
static inline void q32_add(uint32_t a_hi, uint32_t a_lo,
                           uint32_t b_hi, uint32_t b_lo,
                           uint32_t* r_hi, uint32_t* r_lo)
{
    COUNTS3[4] += 1;
    uint32_t lo = a_lo + b_lo;
    uint32_t carry = (lo < a_lo);
    uint32_t hi = a_hi + b_hi + carry;
    *r_hi = hi; *r_lo = lo;
}

// Absolute value of int32 as uint32 magnitude
static inline uint32_t q16_abs_as_u32(int32_t a){
    COUNTS3[5] += 1;
    if (a >= 0) return (uint32_t)a;
    return (~(uint32_t)a) + 1u;
}

// EXACT Square int32 to uint64 (hi:lo parts)
static inline void q16_square_to_q32(int32_t a, uint32_t* hi, uint32_t* lo){
    COUNTS2[5] += 1;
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
    COUNTS4[0] += 1;
    for (int i = 0; i < n; ++i){
        uint32_t p_hi, p_lo;
        q16_square_to_q32(x[i], &p_hi, &p_lo); 
        q32_add(hi, lo, p_hi, p_lo, &hi, &lo);
    }
    *s2_hi = hi; *s2_lo = lo;
}

// Compute integer square root of a 64-bit value given as hi:lo (Q32.32)
static inline uint32_t q32_sqrt(uint32_t hi, uint32_t lo) {
    COUNTS3[6] += 1;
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
    COUNTS3[7] += 1;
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
    COUNTS3[8] += 1;
    if (*lo < old) *hi += 1u;  // carry
}

// Compare (rem_hi:rem) >= den
static inline int rem_ge_den(uint32_t rem_hi, uint32_t rem, uint32_t den){
    COUNTS3[9] += 1;
    return rem_hi || (rem >= den);
}

// Subtract den from (rem_hi:rem), rem_hi is 0 or 1
static inline void rem_sub_den(uint32_t* rem_hi, uint32_t* rem, uint32_t den){
    // if (rem_hi:rem) >= den, then (rem_hi:rem) -= den
    uint32_t old = *rem;
    COUNTS3[10] += 1;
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
    COUNTS2[6] += 1;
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
    COUNTS2[7] += 1;
    // 1) s2 + n/2  → (hi:lo)
    uint32_t hi = s2_hi, lo = s2_lo;
    q32_add_lo(&hi, &lo, (n >> 1));

    // 2) (hi:lo) / n  → ex2_hi:ex2_lo
    q32_int_div_to_q32(hi, lo, n, ex2_hi, ex2_lo);
}

// Saturating subtraction (32-bit)
static inline int32_t q16_sat_sub(int32_t a, int32_t b){
    COUNTS3[11] += 1;
    int32_t r = a - b;
    // note: check overflow
    if (((a ^ b) & (a ^ r)) < 0){
        return (a < b) ? INT32_MIN : INT32_MAX;
    }
    return r;
}

// Round (s_hi:s_lo) / n to nearest int32, no int64
static inline int32_t q32_int_div_to_q16(int32_t s_hi, uint32_t s_lo, uint32_t n){
    COUNTS3[12] += 1;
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
    COUNTS4[1] += 1;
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
    COUNTS4[2] += 1;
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
    COUNTS4[3] += 1;
    for(int i=0;i<M;++i) for(int j=0;j<N;++j) y[i*N+j] = q16_add(y[i*N+j], b[j]);
}

// =================== HELPER ======================================================= (END)



// =================== SWIN TRANSFORMER ============================================= (BEGIN)
// -------------- Model dims (Swin-Tiny 224) ---------------
// Stage dims: C=[96,192,384,768], windows=7, patch4x4 stride4
#define IMG_H 224
#define IMG_W 224
#define PATCH 4
#define WINSZ 7
#define NUM_CLASSES 1000

// Set as 1 to use pooled (small input) for faster inference. 
#ifdef POOLED_INPUT
#include "pooled_input.h"
#else
#include "data_input.h"
#endif


/* Embedding */
// Patch Embedding weights
static void patch_embed_forward(Arena* A, const int32_t input[3][IMG_H][IMG_W], int32_t* tokens, int* H, int* W) {

    const int OH = int_div(IMG_H, PATCH);
    const int OW = int_div(IMG_W, PATCH);

    *H = OH; *W = OW;
    const int OC = 96, IC = 3, K = 4, STR = 4;

    int32_t* feat = i32_arena_alloc(A, (uint32_t)OC*OH*OW, 1);

    for (int oc=0; oc<OC; ++oc){
        for (int oy=0; oy<OH; ++oy){
            for (int ox=0; ox<OW; ++ox){
                int32_t acc = pe_conv_b[oc];                
                int iy = oy*STR, ix = ox*STR;
                const int32_t* w_oc = &pe_conv_w[oc*IC*K*K]; 
                for (int ic=0; ic<IC; ++ic){
                    const int32_t* w_ic = w_oc + ic*K*K;
                    for (int ky=0; ky<K; ++ky){
                        const int32_t* w_row = w_ic + ky*K;
                        for (int kx=0; kx<K; ++kx){
                            int32_t v = input[ic][iy+ky][ix+kx];   
                            int32_t w = w_row[kx];                 
                            acc = q16_add(acc, q16_mul(v, w));
                        }
                    }
                }
                feat[(oc*OH + oy)*OW + ox] = acc;
            }
        }
    }

    // [OC,OH,OW] -> [N, C]
    const int N = OH*OW;
    for (int oy=0; oy<OH; ++oy)
        for (int ox=0; ox<OW; ++ox){
            int n = oy*OW + ox;
            for (int c=0; c<OC; ++c)
                tokens[n*OC + c] = feat[(c*OH + oy)*OW + ox];
        }

    // LN
    for (int n=0; n<N; ++n) {
        q16_layer_norm(tokens + n*OC, OC, pe_ln_g, pe_ln_b, EPS_Q16);
    }
}

#define POOLED_H 32
#define POOLED_W 32
static void patch_embed_forward_from_pooled(Arena* A, const int32_t pooled_input[3072], int32_t* tokens, int* H, int* W) {

    // Calculate output dimensions based on the 32x32 input size
    const int OH = int_div(POOLED_H, PATCH); // 32 / 4 = 8
    const int OW = int_div(POOLED_W, PATCH); // 32 / 4 = 8

    *H = OH; *W = OW;
    const int OC = 96, IC = 3, K = 4, STR = 4;

    int32_t* feat = i32_arena_alloc(A, (uint32_t)OC*OH*OW, 1);

    // --- Patch Embedding Convolution ---
    // This logic is identical to before, but now operates on `pooled_input`.
    for (int oc=0; oc<OC; ++oc){
        for (int oy=0; oy<OH; oy += 1){
            for (int ox=0; ox<OW; ox += 1){
                int32_t acc = pe_conv_b[oc];
                int iy = oy*STR, ix = ox*STR;
                const int32_t* w_oc = &pe_conv_w[oc*IC*K*K];
                for (int ic=0; ic<IC; ++ic){
                    const int32_t* w_ic = w_oc + ic*K*K;
                    for (int ky=0; ky<K; ++ky){
                        const int32_t* w_row = w_ic + ky*K;
                        for (int kx=0; kx<K; ++kx){
                            int32_t v = pooled_input[ic*1024 + (iy+ky)*32 + ix+kx];
                            int32_t w = w_row[kx];
                            acc = q16_add(acc, q16_mul(v, w));
                        }
                    }
                }
                feat[(oc*OH + oy)*OW + ox] = acc;
            }
        }
    }

    // --- Reshape and Layer Norm (Unchanged) ---
    const int N = OH*OW;
    for (int oy=0; oy<OH; ++oy)
        for (int ox=0; ox<OW; ++ox){
            int n = oy*OW + ox;
            for (int c=0; c<OC; ++c)
                tokens[n*OC + c] = feat[(c*OH + oy)*OW + ox];
        }

    for (int n=0; n<N; ++n) {
        q16_layer_norm(tokens + n*OC, OC, pe_ln_g, pe_ln_b, EPS_Q16);
    }
}

// Relative Position Bias
static int g_rel_index[49 * 49];

// Initialize relative position index for window size ws
static void init_relative_position_index(int ws) {
    const int TT = ws * ws;
    const int L  = 2 * ws - 1;   
    for (int hi = 0; hi < ws; ++hi) {
        for (int wi = 0; wi < ws; ++wi) {
            const int pi = hi * ws + wi;
            for (int hj = 0; hj < ws; ++hj) {
                for (int wj = 0; wj < ws; ++wj) {
                    const int pj = hj * ws + wj;
                    const int rel_h = hi - hj;
                    const int rel_w = wi - wj;     
                    const int rh = rel_h + (ws - 1); 
                    const int rw = rel_w + (ws - 1); 
                    const int rpb_idx = rh * L + rw; 
                    g_rel_index[pi * TT + pj] = rpb_idx;
                }
            }
        }
    }
}

/* Window Helpers */
// Cyclic shift: x [H,W,C], shift by sh (can be negative)
static void cyclic_shift(Arena* A, int32_t* x, int H, int W, int C, int sh) {
    int shy = (H > 0) ? q16_mod(sh, H) : 0;
    int shw = (W > 0) ? q16_mod(sh, W) : 0;
    if (shy == 0 && shw == 0) return;

    const size_t HW = (size_t)H * (size_t)W;
    ArenaMark m = arena_mark(A);
    int32_t* tmp = i32_arena_alloc(A, (uint32_t)(HW * (size_t)C), 0);

    for (int y = 0; y < H; ++y) {
        for (int xw = 0; xw < W; ++xw) {
            int ny = y - shy; if (ny < 0) ny += H;
            int nw = xw - shw; if (nw < 0) nw += W;

            int32_t* dst = tmp + (((size_t)ny * (size_t)W + (size_t)nw) * (size_t)C);
            int32_t* src = x   + (((size_t)y  * (size_t)W + (size_t)xw) * (size_t)C);
            i32_memcpy(dst, src, (size_t)C);
        }
    }

    i32_memcpy(x, tmp, HW * (size_t)C);
    arena_release(A, m);
}

// Window partition: x [H,W,C] -> in [nW, ws*ws, C]
static void window_partition(Arena* A, const int32_t* x, int H, int W, int C, int ws,
                             int32_t* out, int* nW) {
    (void)A;

    const int n_h = int_div(H, ws);
    const int n_w = int_div(W, ws);

    const size_t TT = (size_t)ws * (size_t)ws;
    *nW = n_h * n_w;

    for (int by = 0, idx = 0; by < n_h; ++by) {
        const int base_y = by * ws;

        for (int bx = 0; bx < n_w; ++bx, ++idx) {
            const int base_x = bx * ws;

            for (int wy = 0; wy < ws; ++wy) {
                const int y = base_y + wy;
                const size_t src = ((((size_t)y * (size_t)W) + (size_t)base_x) * (size_t)C);
                const size_t dst = ((((size_t)idx * TT) + ((size_t)wy * (size_t)ws)) * (size_t)C);
                i32_memcpy(out + dst, x + src, (size_t)ws * (size_t)C);
            }
        }
    }
}

// Window reverse: in [nW, ws*ws, C] -> x [H,W,C]
static void window_reverse(const int32_t* in, int H, int W, int C, int ws, int32_t* x) {

    const int n_h = int_div(H, ws);
    const int n_w = int_div(W, ws);

    const size_t TT = (size_t)ws * (size_t)ws;

    for (int by = 0, idx = 0; by < n_h; ++by) {
        const int base_y = by * ws;

        for (int bx = 0; bx < n_w; ++bx, ++idx) {
            const int base_x = bx * ws;

            for (int wy = 0; wy < ws; ++wy) {
                const int y = base_y + wy;
                const size_t dst = ((((size_t)y * (size_t)W) + (size_t)base_x) * (size_t)C);
                const size_t src = ((((size_t)idx * TT) + ((size_t)wy * (size_t)ws)) * (size_t)C);
                i32_memcpy(x + dst, in + src, (size_t)ws * (size_t)C);
            }
        }
    }
}


/* Attention */
// QKV projection: X [T,C] -> Q,K,V [T,C] each
static void qkv_project(Arena* A, const int32_t* X, int T, int C, int heads,
    const int32_t* Wqkv, const int32_t* Bqkv,
    int32_t* Qout, int32_t* Kout, int32_t* Vout)
{
    (void)heads;
    const size_t TC3 = (size_t)T * (size_t)(3*C);
    int32_t* tmp = i32_arena_alloc(A, (uint32_t)TC3, 1);

    q16_gemm_rowmajor(X, Wqkv, tmp, T, C, 3*C);
    q16_add_bias(tmp, Bqkv, T, 3*C);

    for (int t = 0; t < T; ++t) {
        const int32_t* src = tmp + (size_t)t * (size_t)(3*C);

        i32_memcpy(Qout + (size_t)t * (size_t)C, src + 0*C, (size_t)C);
        i32_memcpy(Kout + (size_t)t * (size_t)C, src + 1*C, (size_t)C);
        i32_memcpy(Vout + (size_t)t * (size_t)C, src + 2*C, (size_t)C);
    }
}

// Build attention mask for SW-MSA (if shift>0)
static void build_attn_mask(Arena* A,
    int H, int W, int ws, int shift,
    int32_t **mask_out, int *nW_out)
{
    if (shift == 0) { *mask_out = NULL; *nW_out = 0; return; }

    const int nH = int_div(H, ws);
    const int nW = int_div(W, ws);

    const int nWtot = nH * nW, N = ws * ws;

    int *img_mask = (int*)i32_arena_alloc(A, (uint32_t)H*W, 1);

    const int h0=0, h1=H-ws, h2=H-shift, h3=H;
    const int w0=0, w1=W-ws, w2=W-shift, w3=W;
    int cnt = 0;
    for (int hi=0; hi<3; ++hi) {
        const int hs = (hi==0)? h0 : (hi==1? h1 : h2);
        const int he = (hi==0)? h1 : (hi==1? h2 : h3);
        for (int wi=0; wi<3; ++wi) {
            const int xs = (wi==0)? w0 : (wi==1? w1 : w2);
            const int xe = (wi==0)? w1 : (wi==1? w2 : w3);
            for (int y=hs; y<he; ++y)
                for (int x=xs; x<xe; ++x)
                    img_mask[y*W + x] = cnt;
            cnt++;
        }
    }

    int *win = (int*)i32_arena_alloc(A, (uint32_t)nWtot*N, 0);
    for (int by=0, idx=0; by<nH; ++by) {
        for (int bx=0; bx<nW; ++bx, ++idx) {
            for (int wy=0; wy<ws; ++wy) for (int wx=0; wx<ws; ++wx) {
                const int y = by*ws + wy;
                const int x = bx*ws + wx;
                win[idx*N + wy*ws + wx] = img_mask[y*W + x];
            }
        }
    }

    int32_t *mask = i32_arena_alloc(A, (uint32_t)nWtot*N*N, 0);
    const int32_t MASK_SAME = 0, MASK_DIFF = (int32_t)(-100 * ONE_Q16);
    for (int w = 0; w < nWtot; ++w) {
        const int *win_w = win + w*N;
        int32_t *mw = mask + (uint32_t)w * N * N;
        for (int i=0;i<N;++i){
            const int li = win_w[i];
            for (int j=0;j<N;++j){
                const int lj = win_w[j];
                mw[i*N + j] = (li==lj)? MASK_SAME : MASK_DIFF;
            }
        }
    }
    *mask_out = mask;
    *nW_out   = nWtot;
}

// Multi-Head Self-Attention (per window, with optional mask)
static void mhsa_window_masked(
    int32_t* wnd, int T, int C, int heads,
    const int32_t* Wqkv, const int32_t* Bqkv,
    const int32_t* Wproj, const int32_t* Bproj,
    const int32_t* rel_bias_table,
    const int32_t* attn_mask, int mask_stride,
    Arena* A)
{
    const int d = C / heads;

    int32_t *Qm  = i32_arena_alloc(A, (uint32_t)T*C, 1);
    int32_t *Km  = i32_arena_alloc(A, (uint32_t)T*C, 1);
    int32_t *Vm  = i32_arena_alloc(A, (uint32_t)T*C, 1);
    int32_t *Out = i32_arena_alloc(A, (uint32_t)T*C, 1);

    qkv_project(A, wnd, T, C, heads, Wqkv, Bqkv, Qm, Km, Vm);

    uint32_t sqrt_d_q16 = q16_sqrt(((uint32_t)d) << 16) << 8;  
    if (!sqrt_d_q16) sqrt_d_q16 = 1;
    const int32_t inv_sqrt_d_q16 = q16_posinv((int32_t)sqrt_d_q16);

    int32_t* scores = i32_arena_alloc(A, (uint32_t)T*(uint32_t)T, 0);

    for (int h=0; h<heads; ++h){
        const int32_t* Qh = Qm + (size_t)h * (size_t)d;
        const int32_t* Kh = Km + (size_t)h * (size_t)d;
        const int32_t* Vh = Vm + (size_t)h * (size_t)d;
        int32_t*       Oh = Out + (size_t)h * (size_t)d;

        // scores
        for (int i=0;i<T;++i){
            const int32_t* qi = Qh + (size_t)i * (size_t)C;
            for (int j=0;j<T;++j){
                const int32_t* kj = Kh + (size_t)j * (size_t)C;

                int32_t dot = 0; 
                for (int k=0;k<d;++k){
                    dot = q16_add(dot, q16_mul(qi[k], kj[k])); 
                }
                int32_t s_q16 = q16_mul(dot, inv_sqrt_d_q16); 

                const int rpb_idx = g_rel_index[i*T + j];
                const int32_t bias = rel_bias_table ? rel_bias_table[rpb_idx*heads + h] : 0;
                const int32_t mval = attn_mask ? attn_mask[i*mask_stride + j] : 0;

                int32_t s = q16_add(q16_add(s_q16, bias), mval);
                scores[(size_t)i*(size_t)T + (size_t)j] = s;
            }
            q16_softmax(scores + (size_t)i*(size_t)T, T);
        }

        for (int i=0;i<T;++i){
            int32_t* oi = Oh + (size_t)i * (size_t)C;
            for (int k=0;k<d;++k){
                int32_t acc = 0; // Q16
                for (int j=0;j<T;++j){
                    int32_t w  = scores[(size_t)i*(size_t)T + (size_t)j];   
                    const int32_t* vj = Vh + (size_t)j * (size_t)C;
                    acc = q16_add(acc, q16_mul(w, vj[k])); 
                }
                oi[k] = acc;
            }
        }
    }

    q16_gemm_rowmajor(Out, Wproj, wnd, T, C, C);
    q16_add_bias(wnd, Bproj, T, C);
}


/* Feed Forward Network (MLP) */
// MLP block: X [T,C] -> X [T,C] (in-place)
static void mlp_forward(int32_t* X, int T, int C,
    const int32_t* W1, const int32_t* B1,
    const int32_t* W2, const int32_t* B2,
    Arena* A)
{
    const int H = 4*C;
    int32_t* H1 = i32_arena_alloc(A, (uint32_t)T*H, 1);

    q16_gemm_rowmajor(X, W1, H1, T, C, H);
    q16_add_bias(H1, B1, T, H);

    for (size_t i=0,TH=(size_t)T*H;i<TH;++i) H1[i] = gelu_exact_q16_mixed(H1[i]);

    q16_gemm_rowmajor(H1, W2, X, T, H, C);
    q16_add_bias(X, B2, T, C);
}


/* Patch Merge */
// Patch Merging: X [H,W,C] -> X [H/2,W/2,2C] (in-place)
static void patch_merge_arena(int32_t* X, int* H, int* W, int* C,
    const int32_t* red_w, const int32_t* ln_g, const int32_t* ln_b,
    Arena* A)
{
    ArenaMark m = arena_mark(A);

    int H0 = *H, W0 = *W, C0 = *C;

    const int H1 = (H0 >> 1);
    const int W1 = (W0 >> 1);
    const int C1 = (C0 << 1);
    const int N  = H1 * W1;

    // Y: [N, 4*C0] — concat 2x2 patches
    int32_t* Y = i32_arena_alloc(A, (uint32_t)N * (uint32_t)4 * (uint32_t)C0, 1);

    for (int y = 0; y < H1; ++y) {
        for (int x = 0; x < W1; ++x) {
            const int t   = y * W1 + x;
            const int y2  = (y << 1);
            const int x2  = (x << 1);

            const int t00 = (y2     * W0 + x2    );
            const int t10 = ((y2+1) * W0 + x2    );
            const int t01 = (y2     * W0 + (x2+1));
            const int t11 = ((y2+1) * W0 + (x2+1));

            i32_memcpy(Y + (size_t)t * (size_t)(4*C0) + (size_t)(0*C0), X + (size_t)t00 * (size_t)C0, (size_t)C0);
            i32_memcpy(Y + (size_t)t * (size_t)(4*C0) + (size_t)(1*C0), X + (size_t)t10 * (size_t)C0, (size_t)C0);
            i32_memcpy(Y + (size_t)t * (size_t)(4*C0) + (size_t)(2*C0), X + (size_t)t01 * (size_t)C0, (size_t)C0);
            i32_memcpy(Y + (size_t)t * (size_t)(4*C0) + (size_t)(3*C0), X + (size_t)t11 * (size_t)C0, (size_t)C0);
        }
    }

    // LN on each concatenated token
    for (int t = 0; t < N; ++t)
        q16_layer_norm(Y + (size_t)t * (size_t)(4*C0), 4*C0, ln_g, ln_b, EPS_Q16);

    // linear reduction (4*C0 -> 2*C0)
    int32_t* Z = i32_arena_alloc(A, (uint32_t)N * (uint32_t)C1, 1);
    q16_gemm_rowmajor(Y, red_w, Z, N, 4*C0, C1);

    // write back in-place to X
    i32_memcpy(X, Z, (size_t)N * (size_t)C1);

    *H = H1; *W = W1; *C = C1;

    arena_release(A, m);
}


/* Swin Routine */
// Swin Transformer Block
static void swin_block_forward(const char* tag,
    int32_t* X, int H, int W, int C, int heads, int shift,
    const int32_t* ln1_g, const int32_t* ln1_b,
    const int32_t* qkv_w, const int32_t* qkv_b,
    const int32_t* proj_w, const int32_t* proj_b,
    const int32_t* ln2_g, const int32_t* ln2_b,
    const int32_t* fc1_w, const int32_t* fc1_b,
    const int32_t* fc2_w, const int32_t* fc2_b,
    const int32_t* rel_bias_table,
    Arena* A)
{
    // Scratch space
    ArenaMark m = arena_mark(A);

    const int ws = WINSZ;
    const int TT = ws * ws;
    const int T  = H * W;
    int half = (ws >> 1);   // == ws/2
    int half_m  = -half;    // == -ws/2

    // Z = X
    int32_t* Z = i32_arena_alloc(A, (uint32_t)T * (uint32_t)C, 0);
    i32_memcpy(Z, X, (size_t)T * (size_t)C);

    // LN1
    for (int t = 0; t < T; ++t)
        q16_layer_norm(Z + (size_t)t * (size_t)C, C, ln1_g, ln1_b, EPS_Q16);

    // Shift
    if (shift) cyclic_shift(A, Z, H, W, C, half);

    // Mask (if shifted)
    int32_t* attn_mask = NULL; int nW_mask = 0;
    if (shift) build_attn_mask(A, H, W, ws, half, &attn_mask, &nW_mask);

    // Window partition
    int nW = 0;
    int32_t* WN = i32_arena_alloc(A, (uint32_t)T * (uint32_t)C, 0);
    window_partition(A, Z, H, W, C, ws, WN, &nW);

    // Attention (per window)
    for (int widx = 0; widx < nW; ++widx) {
        int32_t* wnd = WN + (size_t)widx * (size_t)TT * (size_t)C;
        const int32_t* mask_w = attn_mask ? (attn_mask + (size_t)widx * (size_t)TT * (size_t)TT) : NULL;

        mhsa_window_masked(wnd, TT, C, heads,
                           qkv_w, qkv_b, proj_w, proj_b,
                           rel_bias_table,
                           mask_w, TT,
                           A);
    }

    // Window reverse
    window_reverse(WN, H, W, C, ws, Z);
    if (shift) cyclic_shift(A, Z, H, W, C, half_m);

    // Residual 1
    for (size_t i=0, N=(size_t)T*(size_t)C; i<N; ++i) X[i] = q16_add(X[i], Z[i]);

    // LN2
    i32_memcpy(Z, X, (size_t)T * (size_t)C);
    for (int t = 0; t < T; ++t)
        q16_layer_norm(Z + (size_t)t * (size_t)C, C, ln2_g, ln2_b, EPS_Q16);

    // MLP + Residual 2
    mlp_forward(Z, T, C, fc1_w, fc1_b, fc2_w, fc2_b, A);
    for (size_t i=0, N=(size_t)T*(size_t)C; i<N; ++i) X[i] = q16_add(X[i], Z[i]);

    // Free scratch
    arena_release(A, m);
}

// Swin Full Forward Pass
static void forward_swin_tiny(Arena* A,
#ifdef POOLED_INPUT
    const int32_t input_img[3072],
#else
    const int32_t input_img[3][IMG_H][IMG_W],
#endif
    int32_t* logits_out,
    int step)
{
    init_relative_position_index(WINSZ);

    int H = 0, W = 0;
    const int C0 = 96;

    int32_t* X = i32_arena_alloc(A, (uint32_t)(56*56*C0), 1);

    // Patch Embed
#ifdef POOLED_INPUT
    patch_embed_forward_from_pooled(A, input_img, X, &H, &W);
#else
    patch_embed_forward(A, input_img, X, &H, &W);
#endif
    int C = C0;

    // Stage 0
    swin_block_forward("layer0_block0",
    X, H, W, 96, 3, 0,
    st0_b0_ln1_g, st0_b0_ln1_b,
    st0_b0_qkv_w, st0_b0_qkv_b,
    st0_b0_proj_w, st0_b0_proj_b,
    st0_b0_ln2_g, st0_b0_ln2_b,
    st0_b0_fc1_w, st0_b0_fc1_b,
    st0_b0_fc2_w, st0_b0_fc2_b,
    st0_b0_rel_bias_table,
    A);

    swin_block_forward("layer0_block1",
    X, H, W, 96, 3, 1,
    st0_b1_ln1_g, st0_b1_ln1_b,
    st0_b1_qkv_w, st0_b1_qkv_b,
    st0_b1_proj_w, st0_b1_proj_b,
    st0_b1_ln2_g, st0_b1_ln2_b,
    st0_b1_fc1_w, st0_b1_fc1_b,
    st0_b1_fc2_w, st0_b1_fc2_b,
    st0_b1_rel_bias_table,
    A);

    patch_merge_arena(X, &H, &W, &C, st0_down_red_w, st0_down_ln_g, st0_down_ln_b, A);

    // Stage 1
    swin_block_forward("layer1_block0",
    X, H, W, 192, 6, 0,
    st1_b0_ln1_g, st1_b0_ln1_b,
    st1_b0_qkv_w, st1_b0_qkv_b,
    st1_b0_proj_w, st1_b0_proj_b,
    st1_b0_ln2_g, st1_b0_ln2_b,
    st1_b0_fc1_w, st1_b0_fc1_b,
    st1_b0_fc2_w, st1_b0_fc2_b,
    st1_b0_rel_bias_table,
    A);

    swin_block_forward("layer1_block1",
    X, H, W, 192, 6, 1,
    st1_b1_ln1_g, st1_b1_ln1_b,
    st1_b1_qkv_w, st1_b1_qkv_b,
    st1_b1_proj_w, st1_b1_proj_b,
    st1_b1_ln2_g, st1_b1_ln2_b,
    st1_b1_fc1_w, st1_b1_fc1_b,
    st1_b1_fc2_w, st1_b1_fc2_b,
    st1_b1_rel_bias_table,
    A);

    patch_merge_arena(X, &H, &W, &C, st1_down_red_w, st1_down_ln_g, st1_down_ln_b, A);

    // Stage 2
    swin_block_forward("layer2_block0",
    X, H, W, 384, 12, 0,
    st2_b0_ln1_g, st2_b0_ln1_b,
    st2_b0_qkv_w, st2_b0_qkv_b,
    st2_b0_proj_w, st2_b0_proj_b,
    st2_b0_ln2_g, st2_b0_ln2_b,
    st2_b0_fc1_w, st2_b0_fc1_b,
    st2_b0_fc2_w, st2_b0_fc2_b,
    st2_b0_rel_bias_table,
    A);

    swin_block_forward("layer2_block1",
    X, H, W, 384, 12, 1,
    st2_b1_ln1_g, st2_b1_ln1_b,
    st2_b1_qkv_w, st2_b1_qkv_b,
    st2_b1_proj_w, st2_b1_proj_b,
    st2_b1_ln2_g, st2_b1_ln2_b,
    st2_b1_fc1_w, st2_b1_fc1_b,
    st2_b1_fc2_w, st2_b1_fc2_b,
    st2_b1_rel_bias_table,
    A);

    swin_block_forward("layer2_block2",
    X, H, W, 384, 12, 0,
    st2_b2_ln1_g, st2_b2_ln1_b,
    st2_b2_qkv_w, st2_b2_qkv_b,
    st2_b2_proj_w, st2_b2_proj_b,
    st2_b2_ln2_g, st2_b2_ln2_b,
    st2_b2_fc1_w, st2_b2_fc1_b,
    st2_b2_fc2_w, st2_b2_fc2_b,
    st2_b2_rel_bias_table,
    A);

    swin_block_forward("layer2_block3",
    X, H, W, 384, 12, 1,
    st2_b3_ln1_g, st2_b3_ln1_b,
    st2_b3_qkv_w, st2_b3_qkv_b,
    st2_b3_proj_w, st2_b3_proj_b,
    st2_b3_ln2_g, st2_b3_ln2_b,
    st2_b3_fc1_w, st2_b3_fc1_b,
    st2_b3_fc2_w, st2_b3_fc2_b,
    st2_b3_rel_bias_table,
    A);

    swin_block_forward("layer2_block4",
    X, H, W, 384, 12, 0,
    st2_b4_ln1_g, st2_b4_ln1_b,
    st2_b4_qkv_w, st2_b4_qkv_b,
    st2_b4_proj_w, st2_b4_proj_b,
    st2_b4_ln2_g, st2_b4_ln2_b,
    st2_b4_fc1_w, st2_b4_fc1_b,
    st2_b4_fc2_w, st2_b4_fc2_b,
    st2_b4_rel_bias_table,
    A);

    swin_block_forward("layer2_block5",
    X, H, W, 384, 12, 1,
    st2_b5_ln1_g, st2_b5_ln1_b,
    st2_b5_qkv_w, st2_b5_qkv_b,
    st2_b5_proj_w, st2_b5_proj_b,
    st2_b5_ln2_g, st2_b5_ln2_b,
    st2_b5_fc1_w, st2_b5_fc1_b,
    st2_b5_fc2_w, st2_b5_fc2_b,
    st2_b5_rel_bias_table,
    A);

    patch_merge_arena(X, &H, &W, &C, st2_down_red_w, st2_down_ln_g, st2_down_ln_b, A);

    // Stage 3
    swin_block_forward("layer3_block0",
    X, H, W, 768, 24, 0,
    st3_b0_ln1_g, st3_b0_ln1_b,
    st3_b0_qkv_w, st3_b0_qkv_b,
    st3_b0_proj_w, st3_b0_proj_b,
    st3_b0_ln2_g, st3_b0_ln2_b,
    st3_b0_fc1_w, st3_b0_fc1_b,
    st3_b0_fc2_w, st3_b0_fc2_b,
    st3_b0_rel_bias_table,
    A);

    #ifndef RISCV
    /* Dump prelogits for swin_head.c. Uncomment to use */
    // #include "util.h"
    // char varname[64];
    // char filename[64];
    // sprintf(varname, "pre12_%d", step);   
    // sprintf(filename, "./test_code/pre12_%d.c", step);   
    // dump_activation_to_cfile(filename, varname, X, H * W * 768);
    #endif

    swin_block_forward("layer3_block1",
    X, H, W, 768, 24, 1,
    st3_b1_ln1_g, st3_b1_ln1_b,
    st3_b1_qkv_w, st3_b1_qkv_b,
    st3_b1_proj_w, st3_b1_proj_b,
    st3_b1_ln2_g, st3_b1_ln2_b,
    st3_b1_fc1_w, st3_b1_fc1_b,
    st3_b1_fc2_w, st3_b1_fc2_b,
    st3_b1_rel_bias_table,
    A);

    /* NOTE: Swin-head starts from here. */

    // Final LN & Pool
    const int TTOK = H * W;  
    for (int t = 0; t < TTOK; ++t)
        q16_layer_norm(X + (size_t)t * 768, 768, final_ln_g, final_ln_b, EPS_Q16);

    int32_t acc[768]; for (int i=0;i<768;++i) acc[i]=0;

    for (int t=0; t<TTOK; ++t){
        const int32_t* xt = X + (size_t)t * 768;
        for (int c=0;c<768;++c) acc[c] = q16_add(acc[c], xt[c]);
    }

    int32_t* cls = i32_arena_alloc(A, 768, 0);

    for (int c = 0; c < 768; ++c) {
        cls[c] = q16_int_div(acc[c], TTOK);
    }

    q16_gemm_rowmajor(cls, head_w, logits_out, 1, 768, NUM_CLASSES);
    for (int i = 0; i < NUM_CLASSES; ++i)
        logits_out[i] = q16_add(logits_out[i], head_b[i]);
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
#ifndef POOLED_INPUT
typedef const int32_t (*Image)[IMG_H][IMG_W];
#endif

int main(void){
    
    // working memory
    Arena A;
    arena_init(&A);

    #if POOLED_INPUT
        const int32_t* inputs[] = { pooled_input0 };
        const int n_labels = 1;
    #else
        const Image inputs[] = { input0, input1, input2, input3, input4, input5, input6, input7, input8, input9 };
        const int n_labels = 1;
    #endif 
    int32_t logits[NUM_CLASSES];
    for (int i = 0; i < n_labels; i++) {
        //counts of calls
        forward_swin_tiny(&A, inputs[i], logits, i);
        result[i] = get_pred(logits);
        for (int i = 0; i < 8; i++) {
            printf("%d \n", COUNTS1[i]);
        }
        
        for (int i = 0; i < 8; i++) {
            printf("%d \n", COUNTS2[i]);
        }
 
        for (int i = 0; i < 13; i++) {
            printf("%d \n", COUNTS3[i]);
        }
   
        for (int i = 0; i < 4; i++) {
            printf("%d \n", COUNTS4[i]);
        }
        printf("\n");

        //runtime
        clock_t start, end;
        double cpu_time_used;
        int N = 10000000;

        start = clock();
        for (int i = 0; i < N; i++) {q16_posinv(46436436);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);
        

        start = clock();
        for (int i = 0; i < N; i++) {q16_sqrt(INT32_MAX);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q16_add(46436436, 89458975);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        uint32_t a = 0;
        uint32_t b = 0;
        start = clock();
        for (int i = 0; i < N; i++) {q16_mul_to_q32(46436436, 89458975, &a, &b);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        a = 46436436;
        b = 89458975;
        start = clock();
        for (int i = 0; i < N; i++) {q32_to_q16(&a, &b);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        N = 1000;

        start = clock();
        for (int i = 0; i < N; i++) {q16_int_div(46436436, 89);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*1000000);
        printf("%f \n", cpu_time_used);
        
        start = clock();
        for (int i = 0; i < N; i++) {q16_mod(46436436, 89);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*1000000);
        printf("%f \n", cpu_time_used);
    
        start = clock();
        for (int i = 0; i < N; i++) {int_div(46436436, 89);}
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*1000000);
        printf("%f \n", cpu_time_used);

        N = 10000000;

        start = clock();
        for (int i = 0; i < N; i++) {q16_mul(1098748, 46436436);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);


        start = clock();
        for (int i = 0; i < N; i++) {q16_exp(1098748);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        

        a = 0;
        b = 0;
        start = clock();
        for (int i = 0; i < N; i++) {q16_square_to_q32(1098748, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);


        a = 0;
        b = 0;
        start = clock();
        for (int i = 0; i < N; i++) {q32_int_div_to_q32(1098748, 12983983, 54, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        a = 0;
        b = 0;
        start = clock();
        for (int i = 0; i < N; i++) {get_q32_ex2(1098748, 12983983, 54, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_int_div(1098748, 12983983, 54);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_mul_to_q64(1098748, 12983983, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_ge(1098748, 12983983, 9486984, 97463985);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_sub(1098748, 12983983, 9486984, 97463985, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);


        start = clock();
        for (int i = 0; i < N; i++) {q32_add(1098748, 12983983, 9486984, 97463985, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);
    
        start = clock();
        for (int i = 0; i < N; i++) {q16_abs_as_u32(-61098748);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_sqrt(93868569, 456878497);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("sqrt32 %f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_q16_add_eps(4563634, 463463464, EPS_Q16, &a, &b);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);


        a = 985897567;
        b = 97694395;
        start = clock();
        for (int i = 0; i < N; i++) {q32_add_lo(&a, &b, 9485897);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {rem_ge_den(48783474, 487659, 9485897);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {rem_sub_den(&a, &b, 9485897);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q16_sat_sub(43658994, 9485897);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);

        start = clock();
        for (int i = 0; i < N; i++) {q32_int_div_to_q16(43658994, 9485897, 10);        }
        end = clock();
        cpu_time_used = ((double) (end - start)/ CLOCKS_PER_SEC*100);
        printf("%f \n", cpu_time_used);
    }

#ifdef RISCV
    // Doorbell for TB
    SIM_FINISH_ADDR = 1;
    while(1) {;}
#endif

    return 0;
}
// =================== INFERENCE ROUTINE ============================================ (END)