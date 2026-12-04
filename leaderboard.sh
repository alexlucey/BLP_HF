#!/bin/bash

SCORES="scoreboard.txt"

sleep 1
clear

GOLD="\033[93m"
SILVER="\033[37m"
BRONZE="\033[38;5;94m"
END="\033[0m"

# első érték "üres" mert a rank változó szerint indexelünk
COLORS=("" "$GOLD" "$SILVER" "$BRONZE")

echo "----------------------------"
echo "         LEADERBOARD        "
echo "----------------------------"

rank=1

# sort => ':' szerint szeparálja a sorokat, 2.oszlop (eredmény) szerint csökkenő sorrend
# read => a pipe miatt a stdout-jára kapja a rendezett eredményeket, ':'-szerint felbontja a sort 2 változóba
sort -t':' -k2 -nr "$SCORES" | head -n 3 | while IFS=':' read -r user score; do
    echo -e "${COLORS[rank]}#$rank${END}: $user scored$score"
    ((rank++))
done

echo "----------------------------"
echo "      YOUR SCORE            "
echo "----------------------------"
#scoreboard.txt utolsó sora = az aktuális eredmény
tail -n 1 "$SCORES"