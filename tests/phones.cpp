#include "../TwisterS3/Phones.h"
#include <cassert>
int main(){
  Phones p;
  const char *a="0123456789abcdef0123456789abcdef",*b="abcdef0123456789abcdef0123456789";
  assert(p.identify(0,a)<0 && !p.enroll(0,a,false) && !p.enroll(1,"",false));
  assert(p.enroll(1,a,false)&&p.identify(1,a)==0);
  assert(p.identify(2,a)<0&&p.identify(1,b)<0&&!p.enroll(2,b,false));
  assert(!p.configure(1,1,2)&&!p.configure(4,0,1)&&!p.configure(5,1,1)&&!p.configure(2,3,1));
  assert(p.configure(2,2,2)&&p.enroll(2,b,false)&&!p.configure(2,1,2));
  assert(!p.revoke(0,1)&&!p.revoke(-1,2)&&p.revoke(0,2)&&p.identify(2,b)<0);
  assert(p.enroll(1,b,false)&&p.count()==1&&p.identify(1,a)<0);
  assert(p.enroll(3,a,true)&&p.count()==1&&p.identify(1,b)<0);
  PairCode c;
  c.open(12,0xfffffff0,false);
  assert(c.use(100012,50)&&!c.use(100012,60));
  c.open(12,100,true);
  assert(!c.use(100012,90100));
  c.open(12,100,true);
  for(int i=0;i<5;i++)assert(!c.use(1,200));
  assert(!c.use(100012,201));
}
