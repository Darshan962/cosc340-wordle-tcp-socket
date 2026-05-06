COSC340 Wordle TCP Socket Assignment

Files included:
    1. server.c
    2. client.c
    3. startServer.sh
    4. startClient.sh
    5. target.txt
    6. guess.txt

How to compile and run (turing/Linux)

1. Open one terminal and run:
   ./startServer.sh 5000

2. Open a second terminal and run:
   ./startClient.sh localhost 5000

Description

The server uses TCP sockets. It creates a socket, binds it to the selected port, listens, accepts one client connection, plays one game, closes that client connection, and then waits for the next client.

The client connects to the server using the host and port passed to startClient.sh. It automatically sends START GAME when it starts.

Protocol Summary

    • Client sends: START GAME  
    • Server replies: _____  
    • Client sends valid five-letter guesses  
    • Server replies with a five-character hint  
    • When solved, the server sends the score followed by GAME OVER  

Validation

    • The client checks guesses before sending them  
    • The server also validates received messages  
    • Invalid START GAME causes the server to close the connection  
    • Non-five-letter or non-letter guesses receive: INVALID GUESS  
    • Valid-length words not found in guess.txt receive: INVALID WORD  

Generative AI Use

I used ChatGPT to assist with:
    • restructuring and improving the readability of the README file  
    • identifying and fixing minor syntax and logic errors during development  

All design decisions, implementation, and testing of the client-server application were completed by me based on course lecture materials.

Example prompts used:
    • "Rewrite this README to make it clearer and more structured"  
    • "Help me find errors in this C socket client/server code"  
    • "Where should I add comments to make my code more readable?"  

No code was directly copied from AI tools. All code was written and adapted by me using lecture material. I reviewed and understood all suggested changes before applying them.
