#!/bin/bash
# Adım 5.5 — tepe bellek ölçümü (Valgrind Massif, --stacks=yes), 12 senaryo x TEKRAR.
# Her ölçüm ayrı bir program çalıştırmasıdır (danışman yorumu 20). Massif'in ham çıktıları sonuclar/massif/ altında kalır;
# tepe değer = en büyük (yığın + yığın ek yükü + yığıt) anlık görüntüsü. --time-unit=B: zaman ekseni ayrılan bayt,
# böylece ölçüm makinenin hızından bağımsız ve tekrarlanabilir olur.
# Kullanım (kod klasöründe):  bash araclar/tepe_bellek.sh 5
set -e
TEKRAR=${1:-5}
mkdir -p sonuclar/massif
CSV=sonuclar/bellek.csv
echo "yontem,boyut,k,n,tekrar,tohum,tasiyici_sayisi,tepe_bayt,heap_bayt,heap_ek_bayt,yigit_bayt" > "$CSV"

for yontem in dogrudan hibrit; do
  for boyut in 32 100 320; do
    for esik in "3 5" "5 8"; do
      read k n <<< "$esik"
      for t in $(seq 1 "$TEKRAR"); do
        dosya="sonuclar/massif/${yontem}_${boyut}_${k}_${n}_t${t}.out"
        cikti=$(valgrind --tool=massif --stacks=yes --time-unit=B --massif-out-file="$dosya" \
                ./araclar/tepe_bellek "$yontem" "$boyut" "$k" "$n" "$t" 2>/dev/null) || { echo "HATA: $yontem $boyut ($k,$n) t$t"; exit 1; }
        tepe=$(awk -F= '/^mem_heap_B/{h=$2} /^mem_heap_extra_B/{e=$2} /^mem_stacks_B/{s=$2; if (h+e+s > m) {m=h+e+s; H=h; E=e; S=s}}
                        END {print m "," H "," E "," S}' "$dosya")
        echo "$yontem,$boyut,$k,$n,$t,$cikti,$tepe" >> "$CSV"
        printf "%-9s %3dx%-3d (%d,%d) t%-2d  tepe %s bayt\n" "$yontem" "$boyut" "$boyut" "$k" "$n" "$t" "${tepe%%,*}"
      done
    done
  done
done

echo
echo "OZET: senaryo basina tepe bellek (KB), $TEKRAR tekrar"
awk -F, 'NR > 1 { a = $1 " " $2 "x" $2 " (" $3 "," $4 ")"; if (!(a in n)) sira[++m] = a; n[a]++; t[a] += $8; tt[a] += $8 * $8;
                  if (!(a in mn) || $8 < mn[a]) mn[a] = $8; if ($8 > mx[a]) mx[a] = $8 }
         END { printf "%-26s %10s %10s %10s %10s\n", "senaryo", "ortalama", "std", "en_az", "en_cok";
               for (i = 1; i <= m; i++) { a = sira[i]; o = t[a] / n[a]; v = tt[a] / n[a] - o * o; if (v < 0) v = 0;
                 printf "%-26s %10.1f %10.1f %10.1f %10.1f\n", a, o / 1024, sqrt(v) / 1024, mn[a] / 1024, mx[a] / 1024 } }' "$CSV"
echo
echo "ham veriler: $CSV, sonuclar/massif/"
