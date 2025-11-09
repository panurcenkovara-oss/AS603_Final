//////////////////////////////////////////////////////////////////////////////////
// AS603                                                                        //
// UTILITY CODE                                                                 //
//////////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by Smart Energy-Efficient Design Lab. (SEED), KAIST       //
// All rights reserved.                                                         //
//                                                                              //
//                            Written by Seokhyun Jung    (jsh8186@kaist.ac.kr) //
//                                       Minyoung Choi    (myconejo@kaist.ac.kr)//
//                                       JeongSeop Park   (eddie020@kaist.ac.kr)//
//                            Supervised by Wanyeong Jung (wanyeong@kaist.ac.kr)//
//////////////////////////////////////////////////////////////////////////////////


#ifndef UTIL_H
#define UTIL_H

#include "stddef.h"
#include "stdint.h"

void dump_activation_to_cfile(const char* fname, const char* varname, const int32_t* data, size_t len);

#endif