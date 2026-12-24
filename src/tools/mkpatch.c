/* makes a patch: "VIRV1\0\0\0", old size, new size, ops. op: u32 n>0 copy: n, old offset | add: n|0x80000000, bytes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define K 16
static unsigned char *rd(const char*p,uint32_t*n){FILE*f=fopen(p,"rb");if(!f){perror(p);exit(1);}fseek(f,0,SEEK_END);*n=ftell(f);rewind(f);unsigned char*b=malloc(*n+K);if(fread(b,1,*n,f)!=*n)exit(1);fclose(f);return b;}
static uint32_t H(const unsigned char*p){uint64_t a,b;memcpy(&a,p,8);memcpy(&b,p+8,8);a=(a^(b*0x9E3779B97F4A7C15ull))*0xC2B2AE3D27D4EB4Full;return(uint32_t)(a>>42);}
int main(int c,char**v){uint32_t on,nn;unsigned char*o=rd(v[1],&on),*n=rd(v[2],&nn);FILE*f=fopen(v[3],"wb");
 uint32_t bits=1u<<22,*head=malloc(bits*4),*next=malloc((on/4+1)*4);memset(head,0xff,bits*4);
 for(int64_t i=((int64_t)on-K)/4*4;i>=0;i-=4){uint32_t h=H(o+i);next[i/4]=head[h];head[h]=(uint32_t)i;}
 fwrite("VIRV1\0\0\0",1,8,f);fwrite(&on,4,1,f);fwrite(&nn,4,1,f);
 uint32_t i=0,a=0,ops=0;uint64_t add=0;int64_t d=0;
 #define FLUSH() if(i>a){uint32_t l=(i-a)|0x80000000u;fwrite(&l,4,1,f);fwrite(n+a,1,i-a,f);add+=i-a;ops++;}
 while(i<nn){uint32_t best=0,bo=0;int64_t s=(int64_t)i+d;
  if(s>=0&&s<on){uint32_t l=0;while(i+l<nn&&s+l<on&&n[i+l]==o[s+l])l++;if(l>=12){best=l;bo=(uint32_t)s;}}
  if(best<64&&i+K<=nn){int t=0;for(uint32_t p=head[H(n+i)];p!=0xffffffffu&&t<400;p=next[p/4],t++){uint32_t l=0;while(i+l<nn&&p+l<on&&n[i+l]==o[p+l])l++;if(l>best+8&&l>=K){best=l;bo=p;}}}
  if(best){FLUSH();fwrite(&best,4,1,f);fwrite(&bo,4,1,f);ops++;d=(int64_t)bo-i;i+=best;a=i;}else i++;}
 FLUSH();fclose(f);printf("%s: %u -> %u bytes, %u steps, %llu new bytes\n",v[3],on,nn,ops,(unsigned long long)add);return 0;}
