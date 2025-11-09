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

#pragma once
#include <stdint.h>

#define RESULT_CAP 100


// Q16.16 input tensor shape
#define INPUT_C 3
#define INPUT_H 224
#define INPUT_W 224
#define INPUT_SCALE_Q 16      // Q16.16
#define INPUT_SCALE (1 << INPUT_SCALE_Q)

extern const int32_t input0[3][224][224];
extern const int32_t input1[3][224][224];
extern const int32_t input2[3][224][224];
extern const int32_t input3[3][224][224];
extern const int32_t input4[3][224][224];
extern const int32_t input5[3][224][224];
extern const int32_t input6[3][224][224];
extern const int32_t input7[3][224][224];
extern const int32_t input8[3][224][224];
extern const int32_t input9[3][224][224];