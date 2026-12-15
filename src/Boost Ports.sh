#!/bin/sh
DIR="$(cd "$(dirname "$0")" && pwd)"
APP_DIR="$DIR/boostports"
LOG1="$APP_DIR/boost.log"
LOG2="$DIR/boost-ports.log"

log_launcher() {
  msg="[launcher] $(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null) $1"
  echo "$msg"
  echo "$msg" >> "$LOG1" 2>/dev/null
  echo "$msg" >> "$LOG2" 2>/dev/null
  sync 2>/dev/null
}

log_launcher "iniciando em $DIR"
if [ ! -f "$APP_DIR/boostports" ]; then
  log_launcher "erro: binario nao encontrado"
  exit 127
fi
cd "$APP_DIR" || { log_launcher "erro: nao consegui entrar em $APP_DIR"; exit 1; }
chmod +x ./boostports 2>/dev/null
if [ ! -x ./boostports ]; then
  log_launcher "erro: binario sem permissao de execucao"
  exit 126
fi
./boostports >> "$LOG2" 2>&1
CODE=$?
log_launcher "terminou com codigo $CODE"
sync 2>/dev/null
exit $CODE
