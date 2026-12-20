#include "../Source/LivePair.h"
#include <cassert>
int main(){
 tg::LivePair a,b;
 int values[]={77,10,3,0,1,1,2,3,4,5,6};
 for(int i=0;i<11;i++){a.accept(176,80+i,values[i]);b.accept(191,80+i+(i==4),values[i]);}
 assert(!a.endpoint&&!b.endpoint);
 for(int i=0;i<11;i++)a.accept(191,80+i,values[i]);
 assert((a.endpoint.load()>>42)==49153);
 assert(!b.endpoint);
}
