#ifndef MD5_H  
#define MD5_H  

#include "__def.h"

typedef struct{  
    uint32	count[2];  
    uint32	state[4];  
    uint8	buffer[64];     
}MD5_CTX;  


#define F(x,y,z) ((x & y) | (~x & z))  
#define G(x,y,z) ((x & z) | (y & ~z))  
#define H(x,y,z) (x^y^z)  
#define I(x,y,z) (y ^ (x | ~z))  
#define ROTATE_LEFT(x,n) ((x << n) | (x >> (32-n)))  
#define FF(a,b,c,d,x,s,ac) {a += F(b,c,d) + x + ac; a = ROTATE_LEFT(a,s); a += b;}  

#define GG(a,b,c,d,x,s,ac) {a += G(b,c,d) + x + ac; a = ROTATE_LEFT(a,s); a += b;}

#define HH(a,b,c,d,x,s,ac) {a += H(b,c,d) + x + ac; a = ROTATE_LEFT(a,s); a += b;}  

#define II(a,b,c,d,x,s,ac) {a += I(b,c,d) + x + ac; a = ROTATE_LEFT(a,s); a += b;}       

void MD5Init(MD5_CTX *context);  
void MD5Update(MD5_CTX *context,uint8 *input,uint32 inputlen);  
void MD5Final(MD5_CTX *context,uint8 digest[16]);  
void MD5Transform(uint32 state[4],uint8 block[64]);  
void MD5Encode(uint8 *output,uint32 *input,uint32 len);  
void MD5Decode(uint32 *output,uint8 *input,uint32 len);

#endif