#!/bin/sh
# IA-011 control: does the documented invocation surface a failing matrix?
cd "$(dirname "$0")" || exit 2
printf 'MATRIX_FAIL gcc-release ctest rc=1\n' > fake_matrix.sh
cat >> fake_matrix.sh <<'EOF'
echo "log line to stdout"
echo "log line to stderr" >&2
exit 1
EOF
chmod +x fake_matrix.sh

sh fake_matrix.sh 2>&1 | tee pipe-tee.log >/dev/null
echo "OLD form (cmd | tee log):      shell status seen by automation = $?"

sh fake_matrix.sh >redirect.log 2>&1; rc=$?
echo "NEW form (cmd >log 2>&1; rc):  shell status seen by automation = $rc"
echo "MATRIX_RC echoed by the plan line: $(sh fake_matrix.sh >plan.log 2>&1; echo "MATRIX_RC=$?")"
echo "stderr captured in redirect.log: $(grep -c 'to stderr' redirect.log)"
