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
#include "label.h"

#ifndef RESULT_CAP
#define RESULT_CAP 100
#endif

__attribute__((section(".label"), aligned(4)))
int32_t label[RESULT_CAP] = {875, 412, 781, 923, 447, 48, 291, 532, 509, 431};
