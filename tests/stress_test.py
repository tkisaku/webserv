#!/bin/python3
from locust import HttpUser, task, constant

class WebServerTestUser(HttpUser):
    wait_time = constant(0)

    @task
    def test_root(self):
        self.client.get("/")