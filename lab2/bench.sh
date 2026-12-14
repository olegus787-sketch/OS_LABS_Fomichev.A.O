#!/bin/sh
set -eu
cd "$(dirname "$0")"
make -s lab2
cores=$(getconf _NPROCESSORS_ONLN)
echo 'size,threads,seq_ms,par_ms,speedup,efficiency_pct'
for n in 100000 2000000; do
    for p in 1 2 3 4 "$cores" "$((4*cores))" "$((8*cores))" "$((16*cores))"; do
        for run in 1 2 3; do
            ./lab2 -t "$p" "$n" || exit 1
        done | awk -F '[ =]' -v n="$n" -v p="$p" '
        $5=="OK" {a+=$2; b+=$4; k++}
        END {
            if(k!=3 || !b) exit 1
            printf "%d,%d,%.4f,%.4f,%.4f,%.2f\n",n,p,a/k/1e6,b/k/1e6,a/b,100*a/b/p
        }'
    done
done
