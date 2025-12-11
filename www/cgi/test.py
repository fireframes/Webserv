#!/usr/bin/python3
import os

print("Content-type: text/html\r\n\r\n")

print("<html>")
print("<head><title>CGI Success</title></head>")
print("<body>")
print("<h1>PYTHON EXECUTION SUCCESSFUL!</h1>")
print("</body></html>")

os._exit(0)
