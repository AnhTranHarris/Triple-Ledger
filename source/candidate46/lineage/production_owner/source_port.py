"""Current-identity bridge, not a research adviser/query archive.

Frozen authorized independent native source banks are already bound through
ForwardEntryBank and hg_owner_book_views. The optional Python independent
provider is unbound; activating it requires a separate causal training build.
"""
class Port:
    def __init__(self,engine,handle,q,month,f,s):
        if f or s:raise RuntimeError('production requires live source identities')
        self.q=q;self.month=month;self.calls=0;self.reference_checks=0
        self._query_count=0;self.latest_records=();self.fold_transitions=[]
        self.provider=None;self.publication_sink=None;self._finalized=False
        self.source=None;self.last=None;self.last_candidate=None;self.last_publications=None
        self.offer_history=self
    def __len__(self):return self.calls
    def append(self,row):
        d=int(row['d'])
        if self.last is not None and d<=self.last:raise RuntimeError('source time reversal')
        self.last=d;self.calls+=1
    @property
    def retained_bytes(self):return 0
    def bind_future_provider(self,*args,**kwargs):
        raise RuntimeError('training provider cannot bind to frozen production owner')

class Publication:
    def __init__(self):self.calls=0
    def offer(self,source,row):
        port=source.r99_port
        if not isinstance(port,Port) or port.provider is not None or port.publication_sink is not None or port._finalized or source.month!=port.month:
            raise RuntimeError('unauthorized production source')
        d,now=row['d'],row['dt']
        if int(port.q['t'][d])!=now:raise RuntimeError('source frontier')
        port.source=source;port.append(row);self.calls+=1
    def receipt(self):
        return dict(calls=self.calls,available_query_addresses=0,materialized_queries=0,diagnostic_snapshot_reads=0,duplicate_reference_router_in_production=False,authorized_independent_provider=False)

class CurrentAdmission:
    """The reference observer has no bound alternative candidate; its exact
    output is the protected native dual decision. Do not construct 10 missing
    variant slots, or call a disconnected provider to obtain empty maps."""
    def __init__(self,n):self.counts={'callbacks':0};self.last=-1;self.port=None
    def attach(self,port):
        if not isinstance(port,Port) or self.port is not None:raise RuntimeError('production source attachment')
        self.port=port
    def grow_storage(self,n):pass
    def __call__(self,joint,h,k,d,t,state,parent,dual):
        if self.port is None or k!=self.counts['callbacks'] or d<=self.last or self.port.last!=d or self.port.provider is not None or self.port.last_candidate is not None:
            raise RuntimeError('invalid production admission')
        self.last=d;self.counts['callbacks']+=1
        return dual
