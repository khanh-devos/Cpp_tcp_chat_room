# Cpp_tcp_chat_room

This is a model to simulate a chat room with one server and many clients. This C++ code was built to run on (Linux, Ubuntu).

1. Server:

   - Use "git pull" to download all files.
   - Run it by ./server_sdl

2. Client:

   - Create one client by opening a new tab and run ./client
   - Add another client by opening a new tab and run again ./client

3. Chatting:

   - Server and clients communicating via port 9080 and sockets using TCP type IPv4.
   - We can chat by typing directly into the console at the client tab, press enter to send the message to the server. This message will then be delivered to all other clients by the server.

4. Stop chatting:
   - Press Ctrl+C to stop server or client.
