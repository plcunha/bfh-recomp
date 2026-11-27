#!/usr/bin/env bash
# POC BFH: corrige o maplist.con do cliente para apontar a um level que existe.
#
# Por que: mods/bfheroes/Settings/maplist.con do build 1.42 traz UMA linha
#   maplist.append "Village" "gpm_tdm" 16
# e NÃO existe mods/bfheroes/Levels/Village neste cliente (Levels/: seaside_skirmish,
# seaside_skirmish_night). Qualquer host baseado em maplist tende a falhar por isso.
#
# Uso: ./patch_maplist.sh [zip] [level] [modo]
#   default: /root/bfh-work/poc/bfheroes-game2.zip seaside_skirmish gpm_tut
#
# Seguro: só reescreve o zip de trabalho (não o original em /root/bfh-originals),
# e faz backup do maplist anterior ao lado do zip.
set -euo pipefail

ZIP="${1:-/root/bfh-work/poc/bfheroes-game2.zip}"
LEVEL="${2:-seaside_skirmish}"
MODE="${3:-gpm_tut}"
ENTRY="mods/bfheroes/Settings/maplist.con"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "zip:    $ZIP"
echo "level:  $LEVEL  modo: $MODE"

# backup do conteúdo anterior (fica fora do zip, pequeno)
unzip -p "$ZIP" "$ENTRY" > "$ZIP.maplist.bak" 2>/dev/null || true
echo "backup do maplist anterior: $ZIP.maplist.bak"
cat "$ZIP.maplist.bak" 2>/dev/null || true

mkdir -p "$TMP/mods/bfheroes/Settings"
printf 'maplist.append "%s" "%s" 16\r\n' "$LEVEL" "$MODE" > "$TMP/$ENTRY"
# remove a entrada antiga e insere a nova no mesmo caminho
zip -q -d "$ZIP" "$ENTRY" >/dev/null 2>&1 || true
( cd "$TMP" && zip -q "$ZIP" "$ENTRY" )

echo "novo conteúdo:"
unzip -p "$ZIP" "$ENTRY" | cat -A | head -3
echo "ok"
