#! /usr/bin/python3

import socket
from socket import create_connection

PORT = 9000
DOMAIN = "localhost"

def run():
  client_socket = create_socket()
  print("Connected to redis server!")

  while True:
    cmd = input("> ")
    if cmd == "exit":
      print("goodbye!")
      break
    binary_cmd = encode_cmd(cmd)
    send_cmd(client_socket, binary_cmd)

def send_cmd(sock, data):
  total_sent = 0
  data_size = len(data)
  while total_sent < data_size:
    sent = sock.send(data[total_sent:])
    if sent == 0:
      raise RuntimeError("socket connection broken")
    total_sent += sent



def encode_cmd(cmd):
  """
  Encodes the given cmd in the format our redis expects and returns a binary blob.
  """
  encoded_data = cmd.encode('utf-8')
  byte_len = len(encoded_data)
  return byte_len.to_bytes(4, byteorder='little') + encoded_data

def create_socket():
  sk = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
  sk.connect((DOMAIN, PORT))
  return sk



if __name__ == "__main__":
  run()

