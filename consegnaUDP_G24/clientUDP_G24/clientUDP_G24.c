//Librerie per garantire la portabilità
#if defined (_WIN32)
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

//Procedura per leggere una riga da tastiera e togliere '\n'
void leggiRiga(char *s, int max) {
    int len;
    if (fgets(s, max, stdin) == NULL) {
        s[0] = '\0';
        return;
    }
    len = strlen(s);
    if (len > 0 && s[len - 1] == '\n') {
        s[len - 1] = '\0';
    }
}

//Funzione che restituisce 1 se la stringa contiene solo lettere e cifre, 0 altrimenti */
int alfanumerica(char *s) {
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        if (!isalnum((unsigned char) s[i])) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    //inizializzazione della libreria winsock (solo windows)
    #if defined (_WIN32)
        WSADATA wsaData;
        int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (iResult != 0) {
            printf("error at WSAStartup\n");
            return EXIT_FAILURE;
        }
    #endif

    int sock;
    struct sockaddr_in servAddr;   //indirizzo del server
    struct sockaddr_in fromAddr;   //indirizzo di chi risponde
    unsigned int fromSize;
    char nomeHost[BUFFER_SIZE];
    char portaStr[16];
    int porta;
    char buffer[BUFFER_SIZE];
    int recvMsgSize;
    int i;
    struct hostent *host;
    char *messaggioIniziale = "Ciao server!";

    //LETTURA DI NOME HOST E PORTA DEL SERVER
    printf("Nome host del server: ");
    leggiRiga(nomeHost, BUFFER_SIZE);
    do {
        printf("Porta del server (tra 5000 e 65535): ");
        leggiRiga(portaStr, sizeof(portaStr));
        porta = atoi(portaStr);
    }while(porta < 5000 || porta > 65535);

    //DNS: dal nome dell'host ricavo il suo indirizzo IP
    host = gethostbyname(nomeHost);
    if (host == NULL) {
        ErrorHandler("gethostbyname() fallita: host non trovato\n");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    //CREAZIONE DELLA SOCKET
    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() fallita\n");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    //COSTRUZIONE DELL'INDIRIZZO DEL SERVER
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(porta);
    struct in_addr *ina = (struct in_addr*) host->h_addr_list[0];
    servAddr.sin_addr = *ina;

    //INVIO DEL MESSAGGIO INIZIALE
    if (sendto(sock, messaggioIniziale, strlen(messaggioIniziale), 0,
               (struct sockaddr *) &servAddr, sizeof(servAddr)) != (int) strlen(messaggioIniziale)) {
        ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    //RICEZIONE DI "OK"
    fromSize = sizeof(fromAddr);
    recvMsgSize = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                           (struct sockaddr *) &fromAddr, &fromSize);
    if (recvMsgSize < 0) {
        ErrorHandler("recvfrom() fallita\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    if (servAddr.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
        fprintf(stderr, "Error: received a packet from unknown source.\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    buffer[recvMsgSize] = '\0';
    printf("Ricevuto dal server: %s\n", buffer);

    //INVIO DELLE STRINGHE
    while (1) {
        printf("Inserisci una stringa alfanumerica (invio per terminare): ");
        leggiRiga(buffer, BUFFER_SIZE);

        //stringa vuota: il client termina
        if (strlen(buffer) == 0) {
            sendto(sock, buffer, 0, 0,
                   (struct sockaddr *) &servAddr, sizeof(servAddr));
            break;
        }

        if (!alfanumerica(buffer)) {
            printf("Errore: inserire solo lettere e cifre\n");
            continue;
        }

        if (sendto(sock, buffer, strlen(buffer), 0,
                   (struct sockaddr *) &servAddr, sizeof(servAddr)) != (int) strlen(buffer)) {
            ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso\n");
            continue;
        }

        fromSize = sizeof(fromAddr);
        recvMsgSize = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                               (struct sockaddr *) &fromAddr, &fromSize);
        if (recvMsgSize < 0) {
            ErrorHandler("recvfrom() fallita\n");
            continue;
        }
        if (servAddr.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
            fprintf(stderr, "Error: received a packet from unknown source.\n");
            continue;
        }
        buffer[recvMsgSize] = '\0';

        //visualizza ogni vocale maiuscola ricevuta
        printf("Vocali maiuscole ricevute: ");
        for (i = 0; buffer[i] != '\0'; i++) {
            if (buffer[i] == 'A' || buffer[i] == 'E' || buffer[i] == 'I'
                    || buffer[i] == 'O' || buffer[i] == 'U') {
                printf("%c ", buffer[i]);
            }
        }
        printf("\n");
    }

    //CHIUSURA DELLA SOCKET
    closesocket(sock);
    ClearWinSock();
    return EXIT_SUCCESS;
}
