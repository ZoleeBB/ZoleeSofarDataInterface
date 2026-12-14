#include "src/probe_policy.h"
#include "../include/protocol.h"
#include <cassert>
#include <algorithm>
int main(){
 uint8_t q[8];
 const uint8_t a[]={1,3,4,0x40,0,29,0x85,0x27},b[]={1,3,0x10,0x44,0,19,0x40,0xd2};
 assert(fieldReadAllowed(3,0x0440,29)&&fieldReadAllowed(3,0x1044,19));
 z::readFrame(q,1,3,0x0440,29);assert(std::equal(q,q+8,a));
 z::readFrame(q,1,3,0x1044,19);assert(std::equal(q,q+8,b));
 assert(!fieldReadAllowed(4,0x0440,29)&&!fieldReadAllowed(6,0x0440,29)&&!fieldReadAllowed(16,0x1044,19));
 assert(!fieldReadAllowed(3,0x0440,28)&&!fieldReadAllowed(3,0x1044,20)&&!fieldReadAllowed(3,0x0441,29));
}
