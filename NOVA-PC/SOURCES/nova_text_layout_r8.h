#ifndef NOVA_TEXT_LAYOUT_R8_H
#define NOVA_TEXT_LAYOUT_R8_H
#include "nova_wire.h"

/* No allocation or I/O. A row is a source byte span, never a rewritten string.
 * Break after the last ASCII space/tab that fits; an overlong word is split
 * only between complete Unicode scalars. All spaces survive, including runs
 * at a wrap boundary. CRLF is one hard break; blank logical lines survive and
 * a trailing newline does not manufacture an extra row. Columns count Unicode
 * scalars, not grapheme clusters (the existing bitmap renderer has that metric).
 * An optional row cap fails explicitly; it never reports a truncated success.
 */
typedef enum {NOVA_R8_LAYOUT_OK=0,NOVA_R8_LAYOUT_UTF8,NOVA_R8_LAYOUT_FORMAT,NOVA_R8_LAYOUT_LIMIT} NOVA_R8_LAYOUT_RESULT;
typedef int (*NOVA_R8_ROW_FN)(void *,uint32_t,uint32_t,uint32_t);
static inline NOVA_R8_LAYOUT_RESULT nova_r8_text_walk(const uint8_t *s,size_t n,uint32_t columns,
 uint32_t cap,NOVA_R8_ROW_FN emit,void *ctx,uint32_t *total){
    size_t start=0,pos=0,last=0;uint32_t width=0,rows=0;
    if((!s&&n)||!total||columns<1u||columns>96u||n>UINT32_MAX)return NOVA_R8_LAYOUT_FORMAT;
    while(pos<n){
        uint32_t cp=0;size_t used=0;
        if(!nova_utf8_next(s+pos,n-pos,&cp,&used))return NOVA_R8_LAYOUT_UTF8;
        if(cp=='\n'||cp=='\r'){
            if(rows==cap)return NOVA_R8_LAYOUT_LIMIT;
            if(emit&&!emit(ctx,rows,(uint32_t)start,(uint32_t)pos))return NOVA_R8_LAYOUT_LIMIT;
            rows++;pos+=used;if(cp=='\r'&&pos<n&&s[pos]=='\n')pos++;
            start=pos;last=pos;width=0;continue;
        }
        if((cp<32u&&cp!='\t')||(cp>=127u&&cp<=159u))return NOVA_R8_LAYOUT_FORMAT;
        if(width==columns){
            size_t end=last>start?last:pos;
            if(rows==cap)return NOVA_R8_LAYOUT_LIMIT;
            if(emit&&!emit(ctx,rows,(uint32_t)start,(uint32_t)end))return NOVA_R8_LAYOUT_LIMIT;
            rows++;start=end;pos=end;last=end;width=0;continue;
        }
        pos+=used;width++;if(cp==' '||cp=='\t')last=pos;
    }
    if(pos>start){
        if(rows==cap)return NOVA_R8_LAYOUT_LIMIT;
        if(emit&&!emit(ctx,rows,(uint32_t)start,(uint32_t)pos))return NOVA_R8_LAYOUT_LIMIT;
        rows++;
    }
    *total=rows;return NOVA_R8_LAYOUT_OK;
}
/* UTF8 bytes are copied verbatim. Tabs retain one column by displaying a space;
 * anchors always refer to the unchanged source byte offsets. */
static inline int nova_r8_text_row(char *out,size_t cap,const uint8_t *s,uint32_t start,uint32_t end){
    size_t n=(size_t)(end-start);if(!out||!cap||end<start||n>=cap)return 0;
    for(size_t i=0;i<n;i++)out[i]=s[start+i]=='\t'?' ':(char)s[start+i];out[n]=0;return 1;
}
#endif
