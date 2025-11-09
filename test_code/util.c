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


#include <stdio.h>
#include <stdint.h>

void dump_activation_to_cfile(const char* fname, const char* varname,
                                     const int32_t* data, size_t len)
{
    FILE* f = fopen(fname, "w");
    if (!f) {
        fprintf(stderr, "Failed to open %s for writing\n", fname);
        return;
    }

    fprintf(f, "#include <stdint.h>\n\n");
    fprintf(f, "const int32_t %s[%zu] = {\n", varname, len);

    for (size_t i = 0; i < len; ++i) {
        fprintf(f, "%d,", data[i]);
        if ((i + 1) % 8 == 0) fprintf(f, "\n");
    }

    fprintf(f, "\n};\n");
    fclose(f);
}
