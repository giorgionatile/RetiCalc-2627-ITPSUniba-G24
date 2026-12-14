//Librerie per garantire la portabilità
#if defined (_WIN32) /* se Windows includi l'opportuna libreria per le socket */
#include <winsock2.h>
#else
/* Unix (macOS, Linux): la socket si chiude con close() invece che con closesocket() */
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define BUFFER_SIZE 255 //dimensione massima del buffer per le stringhe
#define PORT 48000 //numero di porta del server

//Procedura per stampare i messaggi di errore
void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

//Procedura per liberare le risorse della libreria winsock su windows
void ClearWinSock() {
#if defined (_WIN32)
    WSACleanup();
#endif
}

//Procedura per convertire in maiuscolo ogni vocale minuscola della stringa
void vocaliMaiuscole(char *s) {
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] == 'a' || s[i] == 'e' || s[i] == 'i' || s[i] == 'o' || s[i] == 'u') {
            s[i] = toupper(s[i]);
        }
    }
}

int main(void) {
    //Inizializzazione della libreria winsock (solo windows)
    #if defined (_WIN32)
        WSADATA wsaData;
        int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (iResult != 0) {
            printf("error at WSAStartup\n");
            return EXIT_FAILURE;
        }
    #endif

    int sock;
    struct sockaddr_in servAddr;  //indirizzo del server
    struct sockaddr_in clntAddr; //indirizzo del client che ha appena scritto
    struct sockaddr_in clienteAttuale; //client che sta usando il server
    int clientePresente = 0; //0 = nessun client servito
    unsigned int clntAddrLen;
    char buffer[BUFFER_SIZE];
    int recvMsgSize;
    struct hostent *host;

    //CREAZIONE DELLA SOCKET
    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() fallita\n");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    //COSTRUZIONE DELL'INDIRIZZO DEL SERVER
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(PORT);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY); //accetta pacchetti su qualsiasi IP della macchina

    //BIND DELLA SOCKET
    if (bind(sock, (struct sockaddr *) &servAddr, sizeof(servAddr)) < 0) {
        ErrorHandler("bind() fallita\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    printf("Server in ascolto sulla porta %d\n", PORT);

    //Il server resta sempre in ascolto senza terminare
    while (1) {
        //RICEZIONE DI UN PACCHETTO
        clntAddrLen = sizeof(clntAddr);
        recvMsgSize = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                               (struct sockaddr *) &clntAddr, &clntAddrLen);
        if (recvMsgSize < 0) {
            ErrorHandler("recvfrom() fallita\n");
            continue;
        }

        /*Nel caso in cui il client preme solo invio
          (per risolvere eventuali problemi di assegnazione della stesa porta al client)*/
        if (recvMsgSize == 0) {
            clientePresente = 0;
            continue;
        }

        buffer[recvMsgSize] = '\0';

        //Se il pacchetto arriva da un client nuovo (IP o porta diversi), e' il messaggio iniziale
        if (clientePresente == 0
                || clntAddr.sin_addr.s_addr != clienteAttuale.sin_addr.s_addr
                || clntAddr.sin_port != clienteAttuale.sin_port) {

            clienteAttuale = clntAddr;
            clientePresente = 1;

            //DNS: dall'indirizzo IP del client ricavo il suo nome
            host = gethostbyaddr((char *) &clntAddr.sin_addr, sizeof(clntAddr.sin_addr), AF_INET);
            if (host != NULL) {
                printf("MSG \"%s\" ricevuto dal client con nomehost: %s\n", buffer, host->h_name);
            } else {
                printf("MSG \"%s\" ricevuto dal client con IP: %s\n", buffer, inet_ntoa(clntAddr.sin_addr));
            }

            if (sendto(sock, "OK", strlen("OK"), 0,
                       (struct sockaddr *) &clntAddr, sizeof(clntAddr)) != (int) strlen("OK")) {
                ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso\n");
            }
        } else {
            //Manipolaziione della stringa
            vocaliMaiuscole(buffer);

            //Rinvio della stringa manipolata al client
            if (sendto(sock, buffer, strlen(buffer), 0,
                       (struct sockaddr *) &clntAddr, sizeof(clntAddr)) != (int) strlen(buffer)) {
                ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso\n");
            }
        }
    }
}
