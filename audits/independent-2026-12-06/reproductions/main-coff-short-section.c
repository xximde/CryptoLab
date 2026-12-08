volatile unsigned audit_mutable = 7;
unsigned read_mutable(void) { return audit_mutable++; }
