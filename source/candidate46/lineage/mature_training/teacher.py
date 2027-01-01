"""External bounded native strict latency oracle; no callback into trading."""
import ctypes as C
from pathlib import Path
P=C.c_void_p;I=C.c_int
class Teacher:
    def __init__(self,tape,offset,n):
        self.lib=C.CDLL(str(Path(__file__).with_name('teacher_owner.so')))
        self.lib.tl_teacher_open.argtypes=[C.c_char_p,C.c_int64,I];self.lib.tl_teacher_open.restype=P
        self.lib.tl_teacher_query.argtypes=[P,I,I,I,C.POINTER(C.c_double)];self.lib.tl_teacher_query.restype=I
        self.lib.tl_teacher_stat.argtypes=[P,I];self.lib.tl_teacher_stat.restype=C.c_uint64
        self.lib.tl_teacher_close.argtypes=[P];self.lib.tl_teacher_close.restype=None
        self.h=self.lib.tl_teacher_open(str(tape).encode(),offset,n)
        if not self.h:raise RuntimeError('external teacher tape authorization')
    def query(self,d,f,j):
        v=(C.c_double*4)()
        mask=self.lib.tl_teacher_query(self.h,d,f,j,v)
        if mask<0:raise RuntimeError('external teacher causal frontier')
        return mask,tuple(v)
    def stats(self):
        return dict(zip(('quotes_received','delay_transitions','queries','capacity_or_gap_censored','peak_rolling_quotes'),(self.lib.tl_teacher_stat(self.h,k) for k in range(5))))
    def close(self):
        if self.h:self.lib.tl_teacher_close(self.h);self.h=None
