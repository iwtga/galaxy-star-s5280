#!/usr/bin/env bash
# Check a running system from the computer it is plugged into. Usage: ./check.sh
U=http://10.52.80.1; bad=0
t() { if [ "$2" = "$3" ]; then echo "PASS $1"; else echo "FAIL $1 (got '$2', wanted '$3')"; bad=1; fi; }
c() { curl -s -m 5 "$@"; }
t "ping" "$(ping -c 2 -W 2 -q 10.52.80.1 > /dev/null 2>&1 && echo ok)" ok
t "status is valid JSON" "$(c $U/cgi-bin/status | python3 -c 'import json,sys; print(json.load(sys.stdin)["kernel"][:5])' 2>&1)" 3.0.8
t "web page" "$(c -o /dev/null -w '%{http_code}' $U/)" 200
t "text reaches the phone" "$(c -d 'check 123' $U/cgi-bin/say; c $U/cgi-bin/message)" "$(printf 'shown\ncheck 123')"
t "control characters removed" "$(printf 'a\033[2Jb' | c --data-binary @- $U/cgi-bin/say; c $U/cgi-bin/message)" "$(printf 'shown\na[2Jb')"
t "long text is cut" "$(head -c 5000 /dev/zero | tr '\0' A | c --data-binary @- $U/cgi-bin/say > /dev/null; c $U/cgi-bin/message | tr -cd A | wc -c)" 560
t "files outside the web folder are refused" "$(c -o /dev/null -w '%{http_code}' --path-as-is $U/../etc/inittab)" 400
t "computer keeps its own internet route" "$(ip route show default | grep -c 10.52.80)" 0
exit $bad
