#!/bin/bash

BINARY="${1:-prof_bench.exe}"
INPUT_FILE="${2:-raw_profile.txt}"

if [ ! -f "$INPUT_FILE" ]; then
    echo "Ошибка: файл $INPUT_FILE не найден!"
    exit 1
fi

echo "======================================================================"
echo -e "\033[1;36m--- ЧИСЛО ВЫЗОВОВ ЗА 1 ПРОГОН (40 ходов, Hard, 100 прогонов) ---\033[0m"
awk 'BEGIN { printf "%-30s | %16s\n",
             "ФУНКЦИЯ", "ВЫЗОВОВ ЗА 1 ПРОГОН" }'
echo "----------------------------------------------------------------------"

grep -E '^0x[0-9a-fA-F]+' "$INPUT_FILE" | tr -d '\r' | while IFS='|' read -r addr avg total; do
    ADDR=$(echo "$addr" | xargs)
    AVG=$(echo "$avg" | xargs | tr ',' '.')

    FUNC_NAME=$(addr2line -e "$BINARY" -f "$ADDR" 2>/dev/null | head -n 1)

    if [ -z "$FUNC_NAME" ] || [ "$FUNC_NAME" == "??" ] || [[ "$FUNC_NAME" == *"register_frame"* ]]; then
        continue
    fi

    echo "$FUNC_NAME|$AVG"
done | awk -F'|' '{ sum[$1] += $2 } END {
    for (f in sum) printf "%-30s|%16.0f\n", f, sum[f]
}' | sort -t'|' -k2 -nr | awk -F'|' '{ printf "%-30s | %16s\n", $1, $2 }'

echo "======================================================================"