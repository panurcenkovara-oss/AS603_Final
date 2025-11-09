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

#include <stdint.h>
#include "arena.h"

#ifndef WORK_INT32_CAP
#define WORK_INT32_CAP 1 << 24 // int32 words (~64MB)
#endif

__attribute__((section(".arena"), aligned(4)))
int32_t g_work_int32[WORK_INT32_CAP];