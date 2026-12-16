#!/usr/bin/env bash
# Pipeline : compilation C -> génération des nombres (MATLAB) -> calcul (C) -> analyse + graphes (MATLAB)
set -euo pipefail   # arrête le script à la première erreur, y compris dans un pipe

# ---------- configuration ----------
# (un alias ne marche pas dans un script non interactif -> on utilise une variable)
MATLAB=/usr/local/bin/matlab-2021b
SRC=main.c
BIN=./c_square          # nom de l'exécutable utilisé dans le pipe
RESULTS=results.txt

cd "$(dirname "$0")"    # se place dans le dossier du script

# vérifs de base
command -v gcc >/dev/null || { echo "Erreur : gcc introuvable" >&2; exit 1; }
[ -x "$MATLAB" ]          || { echo "Erreur : MATLAB introuvable ($MATLAB)" >&2; exit 1; }
[ -f "$SRC" ]             || { echo "Erreur : $SRC introuvable" >&2; exit 1; }

# ---------- compilation ----------
echo ">> Compilation de $SRC"
gcc -Wall -O2 -o "$BIN" "$SRC" -lm

# ---------- exécution ----------
# gennum (MATLAB) écrit les nombres sur stdout -> lus par le programme C sur stdin
echo ">> Génération des nombres + calcul en C"
"$MATLAB" -batch "gennum" | "$BIN" > "$RESULTS"

[ -s "$RESULTS" ] || { echo "Erreur : $RESULTS est vide" >&2; exit 1; }
echo "   $(wc -l < "$RESULTS") lignes écrites dans $RESULTS"

# ---------- analyse et graphes ----------
echo ">> Analyse et graphes"
"$MATLAB" -batch "analyze('$RESULTS')"

echo ">> Terminé"