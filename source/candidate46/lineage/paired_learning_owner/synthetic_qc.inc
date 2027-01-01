#ifdef TL_PAIR_LEARNING_QC
// Offline stress: deliberately different monetary settlements after fork.
// Compare every numeric relationship/forecast member to an independent
// original learner across the causal pre-divergence and divergent branches.
extern "C" int hg_paired_learning_synthetic_qc(){
 try{
  hg3::Framework shared,branch,ref0,ref1;
  hg41::Ledger dual[2];maxloss::Ledger loss[2];
  for(auto*r:{&shared,&branch,&ref0,&ref1})r->init(64,true);
  for(int x=0;x<2;x++){dual[x].init(128);loss[x].init(128);}
  float fast[180]{},top[84]{};std::array<int64_t,80> clock{};
  uint64_t fields=0;int differences=0;
  for(int j=0;j<100;j++){
   int64_t t=1000LL*j;int b=10000+(j%23)*13,a=b+10;
   for(int x=0;x<2;x++){dual[x].quote(j,t,b,a);loss[x].quote(j,t,b,a);}
   if(j%2==0&&j<80){int k=j/2;
    for(int z=0;z<180;z++)fast[z]=float((z+j)%19-9)/4;for(int z=0;z<84;z++)top[z]=float((z+j)%7-3)/3;
    shared.learn(k,j,t,fast,top,clock,dual[0],loss[0]);
    ref0.learn_reference(k,j,t,fast,top,clock,dual[0],loss[0]);
    ref1.learn_reference(k,j,t,fast,top,clock,dual[1],loss[1]);
    fields+=shared.check_learning(ref0);
    if(k==12){branch.fork_learning_from(shared);fields+=branch.check_learning(ref1);}
    else if(k>12){branch.learn(k,j,t,fast,top,clock,dual[1],loss[1]);fields+=branch.check_learning(ref1);}
    else fields+=shared.check_learning(ref1);
    if(k>12){auto&x=shared.learner(hg3::ACTUAL).published[hg3::ACTUAL][0][0];auto&y=branch.learner(hg3::ACTUAL).published[hg3::ACTUAL][0][0];differences+=x.sum!=y.sum;}
    for(int x=0;x<2;x++){dual[x].fill(2*k,j,t,b,a,k%2,1);loss[x].fill(2*k,j,t,b,a,k%2,1);}
   }
   if(j%2==1&&j<80){int k=j/2;for(int x=0;x<2;x++){int net=(k>=12&&x==1)?-200:100;dual[x].settle(2*k,j,t,net);loss[x].settle(2*k,j,t,net);}}
  }
  fprintf(stderr,"PAIR_LEARNING_SYNTHETIC fields=%llu distinct_post_fork_publications=%d\n",(unsigned long long)fields,differences);
  return differences>0?1:0;
 }catch(const std::exception&e){fprintf(stderr,"PAIR_LEARNING_SYNTHETIC failure: %s\n",e.what());return 0;}
}
#endif
