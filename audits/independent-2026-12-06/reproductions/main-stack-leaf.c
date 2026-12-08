int crypto_audit_leaf(int n) { volatile unsigned char buf[8192]; buf[0]=(unsigned char)n; buf[8191]=7; return buf[0]+buf[8191]; }
