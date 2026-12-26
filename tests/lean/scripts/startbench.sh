#!/usr/bin/env bash
# startbench.sh NAME PORT BINARY [LIBDIR]: tests/lean/startbench.c after a cold boot of
# a1200-31-mui38 (cycle-exact FS-UAE), with LIBDIR's OpenMUI or MUI 3.8: a first run that loads
# everything, and a second one while the first holds the library.
set -u
NAME=$1; PORT=$2; BIN=$3; LIB=${4:-}
S=$(cd "$(dirname "$0")" && pwd); M=a1200-31-mui38
export WASABI_HOST=127.0.0.1 WASABI_PORT=$PORT
CFG=(--config 'uae_cpu_cycle_exact = true' --config 'uae_blitter_cycle_exact = true'
     --config 'uae_cycle_exact = true' --config 'warp_mode = 1')
boot() {
  amiga-test $M stop --as $NAME >/dev/null 2>&1
  ( amiga-test $M start --as $NAME --port $PORT "${CFG[@]}" >/dev/null 2>&1 < /dev/null & )
  for i in $(seq 1 60); do sleep 1; wasabi ping >/dev/null 2>&1 && break; done; sleep 3
}
amiga-test $M reset --as $NAME >/dev/null 2>&1
boot
if [ -n "$LIB" ]; then "$S/putlib.sh" "$LIB/muimaster.library" >/dev/null; boot; fi
wasabi put "$BIN" RAM:startbench >/dev/null; wasabi run "protect RAM:startbench +e" >/dev/null; sleep 5
wasabi run --max-time 60 "run >NIL: <NIL: RAM:startbench >RAM:first hold" >/dev/null
sleep 8
echo "-- library in memory"; wasabi run --max-time 60 "stack 40000
RAM:startbench"
wasabi kill startbench >/dev/null 2>&1; sleep 2
echo "-- cold"; wasabi run --max-time 20 "type RAM:first"
amiga-test $M stop --as $NAME >/dev/null 2>&1
