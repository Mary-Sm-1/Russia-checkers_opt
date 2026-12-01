#!/bin/bash

BINARY="${1:-checkers_prof.exe}"
INPUT_FILE="${2:-raw_profile.txt}"

TOTAL_TIME=$(grep "TOTAL GAME TIME" "$INPUT_FILE" \
    | sed -E 's/.*TOTAL GAME TIME: *([0-9.]+).*/\1/' | head -n1)

if [ -z "$TOTAL_TIME" ] || [ "$TOTAL_TIME" = "0.00" ]; then
    TOTAL_TIME="0.0"
    echo "ВНИМАНИЕ: Не найдено TOTAL GAME TIME."
fi

echo "======================================================================"
echo "ВРЕМЯ СЕССИИ: $TOTAL_TIME сек"
echo "======================================================================"

if ! grep -qE '^0x[0-9a-fA-F]+' "$INPUT_FILE"; then
    echo "ОШИБКА: в $INPUT_FILE нет строк вида '0xADDR ...'."
    exit 1
fi

# Кэшируем вывод nm во временный файл для быстрого поиска
nm -n "$BINARY" > /tmp/symbols.txt 2>/dev/null

# Временный файл для сбора всех результатов
TMP_RESULTS=$(mktemp)

grep -E '^0x[0-9a-fA-F]+' "$INPUT_FILE" | tr -d '\r' | \
while IFS='|' read -r addr time calls pct; do
    ADDR=$(echo "$addr"  | xargs)
    TIME=$(echo "$time"  | xargs)
    CALLS=$(echo "$calls"| xargs)

    DEC_ADDR=$(printf "%d" "$ADDR" 2>/dev/null || echo "0")
    
    if [ "$DEC_ADDR" != "0" ]; then
        FUNC_NAME=$(awk -v target="$DEC_ADDR" '
            /^[0-9a-fA-F]+ [TtWw]/ {
                addr_dec = strtonum("0x" $1);
                if (addr_dec <= target) { name = $3; }
            }
            END { if (name) print name; else print "Unknown" }
        ' /tmp/symbols.txt)
    else
        FUNC_NAME="Unknown"
    fi

    [ -z "$FUNC_NAME" ] && FUNC_NAME="Unknown"

    PERCENT=$(awk -v t="$TIME" -v tot="$TOTAL_TIME" \
              'BEGIN{ if(tot>0) printf "%.2f", (t/tot)*100; else print "0.00" }')

    # Определяем, относится ли функция к GUI
    IS_GUI=0
    if [[ "$FUNC_NAME" == *draw* ]] || [[ "$FUNC_NAME" == *render* ]] || \
       [[ "$FUNC_NAME" == *gui* ]] || [[ "$FUNC_NAME" == *win_size* ]] || \
       [[ "$FUNC_NAME" == *SDL* ]] || [[ "$FUNC_NAME" == *cell* ]] || \
       [[ "$FUNC_NAME" == *anim* ]] || [[ "$FUNC_NAME" == *handle* ]] || \
       [[ "$FUNC_NAME" == *check_draw* ]] || [[ "$FUNC_NAME" == *popup* ]]; then
        IS_GUI=1
    fi

    # Сохраняем строку в формате: IS_GUI|TIME|FUNC_NAME|CALLS|PERCENT
    echo "$IS_GUI|$TIME|$FUNC_NAME|$CALLS|$PERCENT" >> "$TMP_RESULTS"
done

# ==========================================
# ВЫВОД 1: ЛОГИКА (АЛГОРИТМЫ И ДВИЖОК)
# ==========================================
echo ""
echo -e "\033[1;36m--- ЛОГИКА (AI, ENGINE, UTILS) ---\033[0m"
printf "%-35s | %11s | %8s | %10s\n" "ФУНКЦИЯ" "ВРЕМЯ (сек)" "ВЫЗОВОВ" "% ОТ СЕССИИ"
echo "----------------------------------------------------------------------"

grep "^0|" "$TMP_RESULTS" | sort -t'|' -k2 -nr | \
while IFS='|' read -r is_gui time func calls pct; do
    printf "%-35s | %11.6f | %8d | %9s%%\n" "$func" "$time" "$calls" "$pct"
done

# ==========================================
# ВЫВОД 2: ГРАФИКА И ИНТЕРФЕЙС
# ==========================================
echo ""
echo -e "\033[90m--- ГРАФИКА / GUI ---\033[0m"
printf "\033[90m%-35s | %11s | %8s | %10s\033[0m\n" "ФУНКЦИЯ" "ВРЕМЯ (сек)" "ВЫЗОВОВ" "% ОТ СЕССИИ"
echo -e "\033[90m----------------------------------------------------------------------\033[0m"

grep "^1|" "$TMP_RESULTS" | sort -t'|' -k2 -nr | \
while IFS='|' read -r is_gui time func calls pct; do
    printf "\033[90m%-35s | %11.6f | %8d | %9s%%\033[0m\n" "$func" "$time" "$calls" "$pct"
done

echo "======================================================================"

rm -f "$TMP_RESULTS" /tmp/symbols.txt