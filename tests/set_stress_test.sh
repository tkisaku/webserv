#!/bin/bash
cd ~/CommonCore/webserv/vogsphere/tests
python3 -m venv .venv
source .venv/bin/activate
pip install locust
chmod +x stress_test.py
locust -f stress_test.py