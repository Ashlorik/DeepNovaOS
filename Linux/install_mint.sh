#!/usr/bin/env bash
set -euo pipefail
sudo apt update
sudo apt install -y python3 python3-venv python3-tk python3-pip
python3 -m venv .venv
. .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
printf '\nDeepNova Stream installed. Start it with:\n  source .venv/bin/activate\n  python deepnova_stream.py\n'
printf '\nFor USB permissions, run:\n  sudo usermod -aG dialout "$USER"\nThen log out and back in.\n'
