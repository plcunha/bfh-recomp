#!/bin/bash
# (card t_52fcc0f8) sobe o fesl_poc com a linha do tempo FESL_TS=1
cd /root/bfh-work/poc || exit 1
export FESL_TS=1
export PYTHONUNBUFFERED=1
exec ./venv/bin/python fesl_poc.py --port 18270 --tls auto
