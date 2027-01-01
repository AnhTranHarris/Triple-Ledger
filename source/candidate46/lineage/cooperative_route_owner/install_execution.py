"""Optimize native paired owner after its isolated direct-context generation."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def replace(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
replace('struct ReplayState {','''struct ReplayState {
 // Market-clock expiry scheduled by the oldest resident record. A producer
 // invalidates the deadline at delivery; no historical copy or periodic reset.
 int64_t hft_books_due=INT64_MIN,protection_books_due=INT64_MIN;
 bool flat_mark_valid=false;double flat_mark_balance=0.;
 template<class Books>static void retire_books(Books&books,int64_t now,int64_t&due){
  for(auto&b:books){
   while(!b.empty()&&now-b.front().t>120000)b.pop_front();
   if(!b.empty())due=std::min(due,b.front().t+120001);
  }
 }
''')
replace('st=*state_in;','st=*state_in;flat_mark_valid=false;hft_books_due=protection_books_due=INT64_MIN;')
replace('auto mark_equity=[&](int j){double eq=st.bal,margin=0;', '''auto mark_equity=[&](int j){
  if(open.empty()&&flat_mark_valid&&flat_mark_balance==st.bal)return std::pair<double,double>(st.bal,0.);
  flat_mark_valid=open.empty();flat_mark_balance=st.bal;
  double eq=st.bal,margin=0;''')
replace('if(hft_source){auto now=q[j].t;for(auto*bs:{&hold.actual,&hold.correct})for(auto&b:*bs)while(!b.empty()&&now-b.front().t>120000)b.pop_front();for(auto*bs:{&actual,&correct})for(auto&b:*bs)while(!b.empty()&&now-b.front().t>120000)b.pop_front();}', '''if(hft_source&&q[j].t>=hft_books_due){
   const auto now=q[j].t;hft_books_due=INT64_MAX;
   retire_books(hold.actual,now,hft_books_due);retire_books(hold.correct,now,hft_books_due);
   retire_books(actual,now,hft_books_due);retire_books(correct,now,hft_books_due);
  }''')
replace('}hold.observe(q,j);','''}
  if(!hold.pa.empty()||(!hold.pc.empty()&&j>0&&hold.due(q[j-1].t)))hft_books_due=INT64_MIN;
  hold.observe(q,j);''')
replace('for(auto&r:pend_ca)ca[r.side].push_back(r);','if(!pend_ca.empty()||!pend_cc.empty())protection_books_due=INT64_MIN;for(auto&r:pend_ca)ca[r.side].push_back(r);')
replace('for(auto &r:pend_actual)actual[r.first].push_back(r.second);','if(!pend_actual.empty()||!pend_correct.empty())hft_books_due=INT64_MIN;for(auto &r:pend_actual)actual[r.first].push_back(r.second);')
replace('for(auto &r:pa)prot_actual[r.first].push_back(r.second);','if(!pa.empty()||!pc.empty())protection_books_due=INT64_MIN;for(auto &r:pa)prot_actual[r.first].push_back(r.second);')
# Direct context rewriting may change identifiers elsewhere, but these are
# member-owned books and are not global slots.
replace('''if(protection_source){
    for(auto*bs:{&ca,&cc})for(auto&b:*bs)while(!b.empty()&&now-b.front().t>120000)b.pop_front();
    for(auto*bs:{&prot_actual,&prot_correct})for(auto&b:*bs)while(!b.empty()&&now-b.front().t>120000)b.pop_front();
  }''','''if(protection_source&&now>=protection_books_due){
    protection_books_due=INT64_MAX;
    retire_books(ca,now,protection_books_due);retire_books(cc,now,protection_books_due);
    retire_books(prot_actual,now,protection_books_due);retire_books(prot_correct,now,protection_books_due);
  }''')
binding='''o.dl41.bind_pair_transition(&a.joint_profit,false);a.dl41.bind_pair_transition(&a.joint_profit,true);
  o.loss_book.bind_pair_transition(&a.joint_loss,false);a.loss_book.bind_pair_transition(&a.joint_loss,true);'''
replace(binding,'if(o.pair_schedule!=&a.pair_owned_schedule||a.pair_schedule!=&a.pair_owned_schedule){'+binding+'}')
replace('a.hold.market_peer=&o.hold;', 'a.hold.market_peer=&o.hold;\n  '+binding)
p.write_text(s)
