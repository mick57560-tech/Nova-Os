#ifndef NOVA_PHOTO_FIT_R811_H
#define NOVA_PHOTO_FIT_R811_H
#include <stdint.h>
/* Endpoint-preserving nearest neighbour. When the output span is one pixel,
 * it cannot show both source ends; choose the lower central source pixel.
 * Source dimensions and framebuffer-derived zoom spans are bounded. */
static inline uint32_t nova_r811_photo_sample(uint64_t index,uint64_t span,uint32_t source){
    if(!span||!source||source>512u||index>=span||span>UINT64_C(8589934588))return 0;
    if(span==1u)return (source-1u)/2u;
    return (uint32_t)(index*(uint64_t)(source-1u)/(span-1u));
}
#endif
