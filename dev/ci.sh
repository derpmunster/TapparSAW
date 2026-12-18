R=repos/derpmunster/TapparSAW; RUN=$1
for i in $(seq 1 36); do S=$(gh api $R/actions/runs/$RUN --jq .status); [ "$S" = completed ] && break; sleep 15; done
gh api $R/actions/runs/$RUN/jobs --jq '.jobs[]|"\(.id) \(.name) \(.status) \(.conclusion)", (.steps[]|"    \(.conclusion) \(.name)")'
for J in $(gh api $R/actions/runs/$RUN/jobs --jq '.jobs[]|select(.conclusion=="failure")|.id'); do echo "=== log $J"; gh api $R/actions/jobs/$J/logs > /tmp/ci_$J.log 2>/tmp/ci_err; grep -aE "error|FAIL|Error|undefined|ld:|exception" /tmp/ci_$J.log | grep -avE "error: 0|errors? 0" | cut -c1-260 | sort -u -k2 | head -40; tail -c 300 /tmp/ci_err; done
