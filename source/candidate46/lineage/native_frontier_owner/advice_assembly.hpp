// All original nine-adviser coordinates, using the already pinned NumPy
// float32 tanh loop. Other source equations use the same float32 operation
// order and no contraction. Actual/Profit and independently trained Loss
// use their own 56-coordinate source rows.
static bool assemble_advice(const F*v,int parent,bool available,F*out){
 if(!r99_exact::k.tanh||parent< -1||parent>1)return false;
 const F*a=v,*b=v+56;
 alignas(64) F dx[7],tx[7],dp[7],tp[7],q[1],tq[1];
 auto direct=[](const F*p){return p[0]+4.f*(p[1]-.805011f*p[2])-.15f*p[3];};
 for(int i=0;i<7;i++){dx[i]=direct(b+3+4*i)-direct(a+3+4*i);dp[i]=b[31+i]-a[31+i];}
 q[0]=b[0]-a[0];auto&k=r99_exact::k;
 if(!r99_exact::unary(k.tanh,k.tctx,k.taux,dx,tx,7)||!r99_exact::unary(k.tanh,k.tctx,k.taux,dp,tp,7)||!r99_exact::unary(k.tanh,k.tctx,k.taux,q,tq,1))return false;
 F qual=.65f*(clamp(b[1],0.f,1.f)-clamp(a[1],0.f,1.f))+.35f*tq[0],vv=0; // supplied separately for Actual
 for(int i=0;i<7;i++){auto*p=out+9*i;p[0]=tx[i];p[1]=qual;p[2]=vv;p[3]=parent<0?0:2*parent-1;p[4]=tp[i];if(available)copy_n(a+52,4,p+5);}
 return true;
}
extern "C" int native_advice_assemble(const F*values,int parent,int available,int eligible,int selected,L t,L fill,L*slots,F*actual,F*loss_a,int8_t*state){
 if(!assemble_advice(values,parent,available,actual))return 0;
 F pv=values[3*56+2]-values[2*56+2];for(int i=0;i<7;i++)actual[9*i+2]=pv;
 if(eligible){const F*v=values+4*56;if(!assemble_advice(v,parent,available,loss_a))return 0;F lv=v[56+2]-v[2];for(int i=0;i<7;i++)loss_a[9*i+2]=lv;}
 int n=0,first=-1;L remain=numeric_limits<L>::max();
 for(int i=0;i<3;i++){if(slots[i]<t){if(first<0)first=i;++n;}else remain=min(remain,slots[i]-t);}
 *state=n==0?-1:n==3?6:(n-1)*3+(remain<5000?0:remain<15000?1:2);if(n&&selected>=0)slots[first]=fill+30000;return 1;
}
extern "C" int native_advisers_assembled(int m,int g,int available,int eligible,const F*b99,const F*b61,F*out,uint8_t*valid,int parent,int selected,L t,L fill,L*slots,F*actual,F*loss_a,int8_t*state){
 return native_advisers(m,g,available,eligible,b99,b61,out,valid)&&native_advice_assemble(out,parent,available,eligible,selected,t,fill,slots,actual,loss_a,state);
}
