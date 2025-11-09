//////////////////////////////////////////////////////////////////////////////////
// AS603                                                                        //
// SWIN TINY IN C, Weights in Q16.16 Quantization                               //
//////////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by Smart Energy-Efficient Design Lab. (SEED), KAIST       //
// All rights reserved.                                                         //
//                                                                              //
//                            Written by Seokhyun Jung    (jsh8186@kaist.ac.kr) //
//                                       Minyoung Choi    (myconejo@kaist.ac.kr)//
//                                       JeongSeop Park   (eddie020@kaist.ac.kr)//
//                            Supervised by Wanyeong Jung (wanyeong@kaist.ac.kr)//
//////////////////////////////////////////////////////////////////////////////////

#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
// =================== QUANTIZATION ================================================= (BEGIN)
#define Q         16
#define ONE_Q16   (1 << Q)
#define EPS_Q16 1   // ~= 1.5e-5 (Q16.16)
// =================== QUANTIZATION ================================================= (END)

// =================== CONSTANTS ==================================================== (BEGIN)
// Constants for exp approximation (Horner)
#define LN2_Q16        45426   // ln(2) * 2^16
#define INV_LN2_Q16    94548   // 1/ln(2) * 2^16
#define EXP_C0_Q16     65536   // 1.0 * 2^16
#define EXP_C1_Q16     45426   // ln2
#define EXP_C2_Q16     15705   // (ln2^2)/2
#define EXP_C3_Q16      3633   // (ln2^3)/6
// =================== CONSTANTS ==================================================== (END)

extern const int32_t patch_embed_proj_weight[4608];
extern const int32_t patch_embed_proj_bias[96];
extern const int32_t patch_embed_norm_weight[96];
extern const int32_t patch_embed_norm_bias[96];
extern const int32_t layers_0_blocks_0_norm1_weight[96];
extern const int32_t layers_0_blocks_0_norm1_bias[96];
extern const int32_t layers_0_blocks_0_attn_relative_position_bias_table[507];
extern const int32_t layers_0_blocks_0_attn_qkv_weight[27648];
extern const int32_t layers_0_blocks_0_attn_qkv_bias[288];
extern const int32_t layers_0_blocks_0_attn_proj_weight[9216];
extern const int32_t layers_0_blocks_0_attn_proj_bias[96];
extern const int32_t layers_0_blocks_0_norm2_weight[96];
extern const int32_t layers_0_blocks_0_norm2_bias[96];
extern const int32_t layers_0_blocks_0_mlp_fc1_weight[36864];
extern const int32_t layers_0_blocks_0_mlp_fc1_bias[384];
extern const int32_t layers_0_blocks_0_mlp_fc2_weight[36864];
extern const int32_t layers_0_blocks_0_mlp_fc2_bias[96];
extern const int32_t layers_0_blocks_1_norm1_weight[96];
extern const int32_t layers_0_blocks_1_norm1_bias[96];
extern const int32_t layers_0_blocks_1_attn_relative_position_bias_table[507];
extern const int32_t layers_0_blocks_1_attn_qkv_weight[27648];
extern const int32_t layers_0_blocks_1_attn_qkv_bias[288];
extern const int32_t layers_0_blocks_1_attn_proj_weight[9216];
extern const int32_t layers_0_blocks_1_attn_proj_bias[96];
extern const int32_t layers_0_blocks_1_norm2_weight[96];
extern const int32_t layers_0_blocks_1_norm2_bias[96];
extern const int32_t layers_0_blocks_1_mlp_fc1_weight[36864];
extern const int32_t layers_0_blocks_1_mlp_fc1_bias[384];
extern const int32_t layers_0_blocks_1_mlp_fc2_weight[36864];
extern const int32_t layers_0_blocks_1_mlp_fc2_bias[96];
extern const int32_t layers_1_downsample_norm_weight[384];
extern const int32_t layers_1_downsample_norm_bias[384];
extern const int32_t layers_1_downsample_reduction_weight[73728];
extern const int32_t layers_1_blocks_0_norm1_weight[192];
extern const int32_t layers_1_blocks_0_norm1_bias[192];
extern const int32_t layers_1_blocks_0_attn_relative_position_bias_table[1014];
extern const int32_t layers_1_blocks_0_attn_qkv_weight[110592];
extern const int32_t layers_1_blocks_0_attn_qkv_bias[576];
extern const int32_t layers_1_blocks_0_attn_proj_weight[36864];
extern const int32_t layers_1_blocks_0_attn_proj_bias[192];
extern const int32_t layers_1_blocks_0_norm2_weight[192];
extern const int32_t layers_1_blocks_0_norm2_bias[192];
extern const int32_t layers_1_blocks_0_mlp_fc1_weight[147456];
extern const int32_t layers_1_blocks_0_mlp_fc1_bias[768];
extern const int32_t layers_1_blocks_0_mlp_fc2_weight[147456];
extern const int32_t layers_1_blocks_0_mlp_fc2_bias[192];
extern const int32_t layers_1_blocks_1_norm1_weight[192];
extern const int32_t layers_1_blocks_1_norm1_bias[192];
extern const int32_t layers_1_blocks_1_attn_relative_position_bias_table[1014];
extern const int32_t layers_1_blocks_1_attn_qkv_weight[110592];
extern const int32_t layers_1_blocks_1_attn_qkv_bias[576];
extern const int32_t layers_1_blocks_1_attn_proj_weight[36864];
extern const int32_t layers_1_blocks_1_attn_proj_bias[192];
extern const int32_t layers_1_blocks_1_norm2_weight[192];
extern const int32_t layers_1_blocks_1_norm2_bias[192];
extern const int32_t layers_1_blocks_1_mlp_fc1_weight[147456];
extern const int32_t layers_1_blocks_1_mlp_fc1_bias[768];
extern const int32_t layers_1_blocks_1_mlp_fc2_weight[147456];
extern const int32_t layers_1_blocks_1_mlp_fc2_bias[192];
extern const int32_t layers_2_downsample_norm_weight[768];
extern const int32_t layers_2_downsample_norm_bias[768];
extern const int32_t layers_2_downsample_reduction_weight[294912];
extern const int32_t layers_2_blocks_0_norm1_weight[384];
extern const int32_t layers_2_blocks_0_norm1_bias[384];
extern const int32_t layers_2_blocks_0_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_0_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_0_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_0_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_0_attn_proj_bias[384];
extern const int32_t layers_2_blocks_0_norm2_weight[384];
extern const int32_t layers_2_blocks_0_norm2_bias[384];
extern const int32_t layers_2_blocks_0_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_0_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_0_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_0_mlp_fc2_bias[384];
extern const int32_t layers_2_blocks_1_norm1_weight[384];
extern const int32_t layers_2_blocks_1_norm1_bias[384];
extern const int32_t layers_2_blocks_1_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_1_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_1_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_1_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_1_attn_proj_bias[384];
extern const int32_t layers_2_blocks_1_norm2_weight[384];
extern const int32_t layers_2_blocks_1_norm2_bias[384];
extern const int32_t layers_2_blocks_1_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_1_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_1_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_1_mlp_fc2_bias[384];
extern const int32_t layers_2_blocks_2_norm1_weight[384];
extern const int32_t layers_2_blocks_2_norm1_bias[384];
extern const int32_t layers_2_blocks_2_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_2_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_2_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_2_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_2_attn_proj_bias[384];
extern const int32_t layers_2_blocks_2_norm2_weight[384];
extern const int32_t layers_2_blocks_2_norm2_bias[384];
extern const int32_t layers_2_blocks_2_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_2_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_2_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_2_mlp_fc2_bias[384];
extern const int32_t layers_2_blocks_3_norm1_weight[384];
extern const int32_t layers_2_blocks_3_norm1_bias[384];
extern const int32_t layers_2_blocks_3_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_3_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_3_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_3_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_3_attn_proj_bias[384];
extern const int32_t layers_2_blocks_3_norm2_weight[384];
extern const int32_t layers_2_blocks_3_norm2_bias[384];
extern const int32_t layers_2_blocks_3_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_3_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_3_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_3_mlp_fc2_bias[384];
extern const int32_t layers_2_blocks_4_norm1_weight[384];
extern const int32_t layers_2_blocks_4_norm1_bias[384];
extern const int32_t layers_2_blocks_4_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_4_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_4_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_4_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_4_attn_proj_bias[384];
extern const int32_t layers_2_blocks_4_norm2_weight[384];
extern const int32_t layers_2_blocks_4_norm2_bias[384];
extern const int32_t layers_2_blocks_4_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_4_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_4_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_4_mlp_fc2_bias[384];
extern const int32_t layers_2_blocks_5_norm1_weight[384];
extern const int32_t layers_2_blocks_5_norm1_bias[384];
extern const int32_t layers_2_blocks_5_attn_relative_position_bias_table[2028];
extern const int32_t layers_2_blocks_5_attn_qkv_weight[442368];
extern const int32_t layers_2_blocks_5_attn_qkv_bias[1152];
extern const int32_t layers_2_blocks_5_attn_proj_weight[147456];
extern const int32_t layers_2_blocks_5_attn_proj_bias[384];
extern const int32_t layers_2_blocks_5_norm2_weight[384];
extern const int32_t layers_2_blocks_5_norm2_bias[384];
extern const int32_t layers_2_blocks_5_mlp_fc1_weight[589824];
extern const int32_t layers_2_blocks_5_mlp_fc1_bias[1536];
extern const int32_t layers_2_blocks_5_mlp_fc2_weight[589824];
extern const int32_t layers_2_blocks_5_mlp_fc2_bias[384];
extern const int32_t layers_3_downsample_norm_weight[1536];
extern const int32_t layers_3_downsample_norm_bias[1536];
extern const int32_t layers_3_downsample_reduction_weight[1179648];
extern const int32_t layers_3_blocks_0_norm1_weight[768];
extern const int32_t layers_3_blocks_0_norm1_bias[768];
extern const int32_t layers_3_blocks_0_attn_relative_position_bias_table[4056];
extern const int32_t layers_3_blocks_0_attn_qkv_weight[1769472];
extern const int32_t layers_3_blocks_0_attn_qkv_bias[2304];
extern const int32_t layers_3_blocks_0_attn_proj_weight[589824];
extern const int32_t layers_3_blocks_0_attn_proj_bias[768];
extern const int32_t layers_3_blocks_0_norm2_weight[768];
extern const int32_t layers_3_blocks_0_norm2_bias[768];
extern const int32_t layers_3_blocks_0_mlp_fc1_weight[2359296];
extern const int32_t layers_3_blocks_0_mlp_fc1_bias[3072];
extern const int32_t layers_3_blocks_0_mlp_fc2_weight[2359296];
extern const int32_t layers_3_blocks_0_mlp_fc2_bias[768];
extern const int32_t layers_3_blocks_1_norm1_weight[768];
extern const int32_t layers_3_blocks_1_norm1_bias[768];
extern const int32_t layers_3_blocks_1_attn_relative_position_bias_table[4056];
extern const int32_t layers_3_blocks_1_attn_qkv_weight[1769472];
extern const int32_t layers_3_blocks_1_attn_qkv_bias[2304];
extern const int32_t layers_3_blocks_1_attn_proj_weight[589824];
extern const int32_t layers_3_blocks_1_attn_proj_bias[768];
extern const int32_t layers_3_blocks_1_norm2_weight[768];
extern const int32_t layers_3_blocks_1_norm2_bias[768];
extern const int32_t layers_3_blocks_1_mlp_fc1_weight[2359296];
extern const int32_t layers_3_blocks_1_mlp_fc1_bias[3072];
extern const int32_t layers_3_blocks_1_mlp_fc2_weight[2359296];
extern const int32_t layers_3_blocks_1_mlp_fc2_bias[768];
extern const int32_t norm_weight[768];
extern const int32_t norm_bias[768];
extern const int32_t head_fc_weight[768000];
extern const int32_t head_fc_bias[1000];




// =================== NAME MAPPING (matches your header symbols) =================== (BEGIN)
// Patch Embedding
#define pe_conv_w   patch_embed_proj_weight   // [96,3,4,4] (flattened)
#define pe_conv_b   patch_embed_proj_bias     // [96]
#define pe_ln_g     patch_embed_norm_weight   // [96]
#define pe_ln_b     patch_embed_norm_bias     // [96]

// ---------- Stage 0 (layers.0, C=96, depth=2, heads=3)
#define st0_b0_ln1_g           layers_0_blocks_0_norm1_weight
#define st0_b0_ln1_b           layers_0_blocks_0_norm1_bias
#define st0_b0_qkv_w           layers_0_blocks_0_attn_qkv_weight
#define st0_b0_qkv_b           layers_0_blocks_0_attn_qkv_bias
#define st0_b0_proj_w          layers_0_blocks_0_attn_proj_weight
#define st0_b0_proj_b          layers_0_blocks_0_attn_proj_bias
#define st0_b0_rel_bias_table  layers_0_blocks_0_attn_relative_position_bias_table
#define st0_b0_ln2_g           layers_0_blocks_0_norm2_weight
#define st0_b0_ln2_b           layers_0_blocks_0_norm2_bias
#define st0_b0_fc1_w           layers_0_blocks_0_mlp_fc1_weight
#define st0_b0_fc1_b           layers_0_blocks_0_mlp_fc1_bias
#define st0_b0_fc2_w           layers_0_blocks_0_mlp_fc2_weight
#define st0_b0_fc2_b           layers_0_blocks_0_mlp_fc2_bias

#define st0_b1_ln1_g           layers_0_blocks_1_norm1_weight
#define st0_b1_ln1_b           layers_0_blocks_1_norm1_bias
#define st0_b1_qkv_w           layers_0_blocks_1_attn_qkv_weight
#define st0_b1_qkv_b           layers_0_blocks_1_attn_qkv_bias
#define st0_b1_proj_w          layers_0_blocks_1_attn_proj_weight
#define st0_b1_proj_b          layers_0_blocks_1_attn_proj_bias
#define st0_b1_rel_bias_table  layers_0_blocks_1_attn_relative_position_bias_table
#define st0_b1_ln2_g           layers_0_blocks_1_norm2_weight
#define st0_b1_ln2_b           layers_0_blocks_1_norm2_bias
#define st0_b1_fc1_w           layers_0_blocks_1_mlp_fc1_weight
#define st0_b1_fc1_b           layers_0_blocks_1_mlp_fc1_bias
#define st0_b1_fc2_w           layers_0_blocks_1_mlp_fc2_weight
#define st0_b1_fc2_b           layers_0_blocks_1_mlp_fc2_bias

#define st0_down_ln_g          layers_1_downsample_norm_weight     // NOTE: downsample for next stage lives under layers_1_*
#define st0_down_ln_b          layers_1_downsample_norm_bias
#define st0_down_red_w         layers_1_downsample_reduction_weight

// ---------- Stage 1 (layers.1, C=192, depth=2, heads=6)
#define st1_b0_ln1_g           layers_1_blocks_0_norm1_weight
#define st1_b0_ln1_b           layers_1_blocks_0_norm1_bias
#define st1_b0_qkv_w           layers_1_blocks_0_attn_qkv_weight
#define st1_b0_qkv_b           layers_1_blocks_0_attn_qkv_bias
#define st1_b0_proj_w          layers_1_blocks_0_attn_proj_weight
#define st1_b0_proj_b          layers_1_blocks_0_attn_proj_bias
#define st1_b0_rel_bias_table  layers_1_blocks_0_attn_relative_position_bias_table
#define st1_b0_ln2_g           layers_1_blocks_0_norm2_weight
#define st1_b0_ln2_b           layers_1_blocks_0_norm2_bias
#define st1_b0_fc1_w           layers_1_blocks_0_mlp_fc1_weight
#define st1_b0_fc1_b           layers_1_blocks_0_mlp_fc1_bias
#define st1_b0_fc2_w           layers_1_blocks_0_mlp_fc2_weight
#define st1_b0_fc2_b           layers_1_blocks_0_mlp_fc2_bias

#define st1_b1_ln1_g           layers_1_blocks_1_norm1_weight
#define st1_b1_ln1_b           layers_1_blocks_1_norm1_bias
#define st1_b1_qkv_w           layers_1_blocks_1_attn_qkv_weight
#define st1_b1_qkv_b           layers_1_blocks_1_attn_qkv_bias
#define st1_b1_proj_w          layers_1_blocks_1_attn_proj_weight
#define st1_b1_proj_b          layers_1_blocks_1_attn_proj_bias
#define st1_b1_rel_bias_table  layers_1_blocks_1_attn_relative_position_bias_table
#define st1_b1_ln2_g           layers_1_blocks_1_norm2_weight
#define st1_b1_ln2_b           layers_1_blocks_1_norm2_bias
#define st1_b1_fc1_w           layers_1_blocks_1_mlp_fc1_weight
#define st1_b1_fc1_b           layers_1_blocks_1_mlp_fc1_bias
#define st1_b1_fc2_w           layers_1_blocks_1_mlp_fc2_weight
#define st1_b1_fc2_b           layers_1_blocks_1_mlp_fc2_bias

#define st1_down_ln_g          layers_2_downsample_norm_weight
#define st1_down_ln_b          layers_2_downsample_norm_bias
#define st1_down_red_w         layers_2_downsample_reduction_weight

// ---------- Stage 2 (layers.2, C=384, depth=6, heads=12)
#define st2_b0_ln1_g layers_2_blocks_0_norm1_weight
#define st2_b0_ln1_b layers_2_blocks_0_norm1_bias
#define st2_b0_qkv_w layers_2_blocks_0_attn_qkv_weight
#define st2_b0_qkv_b layers_2_blocks_0_attn_qkv_bias
#define st2_b0_proj_w layers_2_blocks_0_attn_proj_weight
#define st2_b0_proj_b layers_2_blocks_0_attn_proj_bias
#define st2_b0_rel_bias_table layers_2_blocks_0_attn_relative_position_bias_table
#define st2_b0_ln2_g layers_2_blocks_0_norm2_weight
#define st2_b0_ln2_b layers_2_blocks_0_norm2_bias
#define st2_b0_fc1_w layers_2_blocks_0_mlp_fc1_weight
#define st2_b0_fc1_b layers_2_blocks_0_mlp_fc1_bias
#define st2_b0_fc2_w layers_2_blocks_0_mlp_fc2_weight
#define st2_b0_fc2_b layers_2_blocks_0_mlp_fc2_bias

#define st2_b1_ln1_g layers_2_blocks_1_norm1_weight
#define st2_b1_ln1_b layers_2_blocks_1_norm1_bias
#define st2_b1_qkv_w layers_2_blocks_1_attn_qkv_weight
#define st2_b1_qkv_b layers_2_blocks_1_attn_qkv_bias
#define st2_b1_proj_w layers_2_blocks_1_attn_proj_weight
#define st2_b1_proj_b layers_2_blocks_1_attn_proj_bias
#define st2_b1_rel_bias_table layers_2_blocks_1_attn_relative_position_bias_table
#define st2_b1_ln2_g layers_2_blocks_1_norm2_weight
#define st2_b1_ln2_b layers_2_blocks_1_norm2_bias
#define st2_b1_fc1_w layers_2_blocks_1_mlp_fc1_weight
#define st2_b1_fc1_b layers_2_blocks_1_mlp_fc1_bias
#define st2_b1_fc2_w layers_2_blocks_1_mlp_fc2_weight
#define st2_b1_fc2_b layers_2_blocks_1_mlp_fc2_bias

#define st2_b2_ln1_g layers_2_blocks_2_norm1_weight
#define st2_b2_ln1_b layers_2_blocks_2_norm1_bias
#define st2_b2_qkv_w layers_2_blocks_2_attn_qkv_weight
#define st2_b2_qkv_b layers_2_blocks_2_attn_qkv_bias
#define st2_b2_proj_w layers_2_blocks_2_attn_proj_weight
#define st2_b2_proj_b layers_2_blocks_2_attn_proj_bias
#define st2_b2_rel_bias_table layers_2_blocks_2_attn_relative_position_bias_table
#define st2_b2_ln2_g layers_2_blocks_2_norm2_weight
#define st2_b2_ln2_b layers_2_blocks_2_norm2_bias
#define st2_b2_fc1_w layers_2_blocks_2_mlp_fc1_weight
#define st2_b2_fc1_b layers_2_blocks_2_mlp_fc1_bias
#define st2_b2_fc2_w layers_2_blocks_2_mlp_fc2_weight
#define st2_b2_fc2_b layers_2_blocks_2_mlp_fc2_bias

#define st2_b3_ln1_g layers_2_blocks_3_norm1_weight
#define st2_b3_ln1_b layers_2_blocks_3_norm1_bias
#define st2_b3_qkv_w layers_2_blocks_3_attn_qkv_weight
#define st2_b3_qkv_b layers_2_blocks_3_attn_qkv_bias
#define st2_b3_proj_w layers_2_blocks_3_attn_proj_weight
#define st2_b3_proj_b layers_2_blocks_3_attn_proj_bias
#define st2_b3_rel_bias_table layers_2_blocks_3_attn_relative_position_bias_table
#define st2_b3_ln2_g layers_2_blocks_3_norm2_weight
#define st2_b3_ln2_b layers_2_blocks_3_norm2_bias
#define st2_b3_fc1_w layers_2_blocks_3_mlp_fc1_weight
#define st2_b3_fc1_b layers_2_blocks_3_mlp_fc1_bias
#define st2_b3_fc2_w layers_2_blocks_3_mlp_fc2_weight
#define st2_b3_fc2_b layers_2_blocks_3_mlp_fc2_bias

#define st2_b4_ln1_g layers_2_blocks_4_norm1_weight
#define st2_b4_ln1_b layers_2_blocks_4_norm1_bias
#define st2_b4_qkv_w layers_2_blocks_4_attn_qkv_weight
#define st2_b4_qkv_b layers_2_blocks_4_attn_qkv_bias
#define st2_b4_proj_w layers_2_blocks_4_attn_proj_weight
#define st2_b4_proj_b layers_2_blocks_4_attn_proj_bias
#define st2_b4_rel_bias_table layers_2_blocks_4_attn_relative_position_bias_table
#define st2_b4_ln2_g layers_2_blocks_4_norm2_weight
#define st2_b4_ln2_b layers_2_blocks_4_norm2_bias
#define st2_b4_fc1_w layers_2_blocks_4_mlp_fc1_weight
#define st2_b4_fc1_b layers_2_blocks_4_mlp_fc1_bias
#define st2_b4_fc2_w layers_2_blocks_4_mlp_fc2_weight
#define st2_b4_fc2_b layers_2_blocks_4_mlp_fc2_bias

#define st2_b5_ln1_g layers_2_blocks_5_norm1_weight
#define st2_b5_ln1_b layers_2_blocks_5_norm1_bias
#define st2_b5_qkv_w layers_2_blocks_5_attn_qkv_weight
#define st2_b5_qkv_b layers_2_blocks_5_attn_qkv_bias
#define st2_b5_proj_w layers_2_blocks_5_attn_proj_weight
#define st2_b5_proj_b layers_2_blocks_5_attn_proj_bias
#define st2_b5_rel_bias_table layers_2_blocks_5_attn_relative_position_bias_table
#define st2_b5_ln2_g layers_2_blocks_5_norm2_weight
#define st2_b5_ln2_b layers_2_blocks_5_norm2_bias
#define st2_b5_fc1_w layers_2_blocks_5_mlp_fc1_weight
#define st2_b5_fc1_b layers_2_blocks_5_mlp_fc1_bias
#define st2_b5_fc2_w layers_2_blocks_5_mlp_fc2_weight
#define st2_b5_fc2_b layers_2_blocks_5_mlp_fc2_bias

#define st2_down_ln_g          layers_3_downsample_norm_weight
#define st2_down_ln_b          layers_3_downsample_norm_bias
#define st2_down_red_w         layers_3_downsample_reduction_weight

// ---------- Stage 3 (layers.3, C=768, depth=2, heads=24)
#define st3_b0_ln1_g           layers_3_blocks_0_norm1_weight
#define st3_b0_ln1_b           layers_3_blocks_0_norm1_bias
#define st3_b0_qkv_w           layers_3_blocks_0_attn_qkv_weight
#define st3_b0_qkv_b           layers_3_blocks_0_attn_qkv_bias
#define st3_b0_proj_w          layers_3_blocks_0_attn_proj_weight
#define st3_b0_proj_b          layers_3_blocks_0_attn_proj_bias
#define st3_b0_rel_bias_table  layers_3_blocks_0_attn_relative_position_bias_table
#define st3_b0_ln2_g           layers_3_blocks_0_norm2_weight
#define st3_b0_ln2_b           layers_3_blocks_0_norm2_bias
#define st3_b0_fc1_w           layers_3_blocks_0_mlp_fc1_weight
#define st3_b0_fc1_b           layers_3_blocks_0_mlp_fc1_bias
#define st3_b0_fc2_w           layers_3_blocks_0_mlp_fc2_weight
#define st3_b0_fc2_b           layers_3_blocks_0_mlp_fc2_bias

#define st3_b1_ln1_g           layers_3_blocks_1_norm1_weight
#define st3_b1_ln1_b           layers_3_blocks_1_norm1_bias
#define st3_b1_qkv_w           layers_3_blocks_1_attn_qkv_weight
#define st3_b1_qkv_b           layers_3_blocks_1_attn_qkv_bias
#define st3_b1_proj_w          layers_3_blocks_1_attn_proj_weight
#define st3_b1_proj_b          layers_3_blocks_1_attn_proj_bias
#define st3_b1_rel_bias_table  layers_3_blocks_1_attn_relative_position_bias_table
#define st3_b1_ln2_g           layers_3_blocks_1_norm2_weight
#define st3_b1_ln2_b           layers_3_blocks_1_norm2_bias
#define st3_b1_fc1_w           layers_3_blocks_1_mlp_fc1_weight
#define st3_b1_fc1_b           layers_3_blocks_1_mlp_fc1_bias
#define st3_b1_fc2_w           layers_3_blocks_1_mlp_fc2_weight
#define st3_b1_fc2_b           layers_3_blocks_1_mlp_fc2_bias

// Final norm & head
#define final_ln_g   norm_weight
#define final_ln_b   norm_bias
#define head_w       head_fc_weight     // [1000, 768] in PyTorch
#define head_b       head_fc_bias       // [1000]
// =================== NAME MAPPING (matches your header symbols) =================== (END)

#ifdef __cplusplus
}
#endif