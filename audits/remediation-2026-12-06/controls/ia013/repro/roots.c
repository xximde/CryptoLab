extern int crypto_audit_leaf(int);
int crypto_mlkem1024_keygen(void) { return crypto_audit_leaf(1); }
int crypto_mlkem1024_encaps(void) { return crypto_audit_leaf(1); }
int crypto_mlkem1024_decaps(void) { return crypto_audit_leaf(1); }
int crypto_mldsa87_keygen(void) { return crypto_audit_leaf(1); }
int crypto_mldsa87_sign(void) { return crypto_audit_leaf(1); }
int crypto_mldsa87_verify(void) { return crypto_audit_leaf(1); }
int crypto_sntrup1277_keygen(void) { return crypto_audit_leaf(1); }
int crypto_sntrup1277_encaps(void) { return crypto_audit_leaf(1); }
int crypto_sntrup1277_decaps(void) { return crypto_audit_leaf(1); }
int crypto_slh256f_keygen(void) { return crypto_audit_leaf(1); }
int crypto_slh256f_sign(void) { return crypto_audit_leaf(1); }
int crypto_slh256f_verify(void) { return crypto_audit_leaf(1); }
