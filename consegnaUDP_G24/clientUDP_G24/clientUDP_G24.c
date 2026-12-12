/* Client UDP: contatta il server, riceve "OK", poi invia stringhe
   e visualizza le vocali maiuscole ricevute, finche' non si inserisce
   la stringa vuota */

/* Direttive per il preprocessore */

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

#define BUFFER_SIZE 255 /* lunghezza massima di un messaggio */

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined (_WIN32)
    WSACleanup();
#endif
}

/* legge una riga da tastiera e toglie l'a capo finale */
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

/* restituisce 1 se la stringa contiene solo lettere e cifre, 0 altrimenti */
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
#if defined (_WIN32)
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("error at WSAStartup\n");
        return EXIT_FAILURE;
    }
#endif

    int sock;
    struct sockaddr_in servAddr;   /* indirizzo del server */
    struct sockaddr_in fromAddr;   /* indirizzo di chi risponde */
    unsigned int fromSize;
    char nomeHost[BUFFER_SIZE];
    char portaStr[16];
    int porta;
    char buffer[BUFFER_SIZE];
    int recvMsgSize;
    int i;
    struct hostent *host;
    char *messaggioIniziale = "Ciao server!";

    /* LETTURA DI NOME HOST E PORTA DEL SERVER */
    printf("Nome host del server: ");
    leggiRiga(nomeHost, BUFFER_SIZE);
    printf("Porta del server: ");
    leggiRiga(portaStr, sizeof(portaStr));
    porta = atoi(portaStr);

    /* DNS: dal nome dell'host ricavo il suo indirizzo IP */
    host = gethostbyname(nomeHost);
    if (host == NULL) {
        ErrorHandler("gethostbyname() fallita: host non trovato\n");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    /* CREAZIONE DELLA SOCKET */
    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() fallita\n");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    /* COSTRUZIONE DELL'INDIRIZZO DEL SERVER */
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(porta);
    memcpy(&servAddr.sin_addr, host->h_addr_list[0], host->h_length);

    /* INVIO DEL MESSAGGIO INIZIALE (punto 1) */
    if (sendto(sock, messaggioIniziale, strlen(messaggioIniziale), 0,
               (struct sockaddr *) &servAddr, sizeof(servAddr)) != (int) strlen(messaggioIniziale)) {
        ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    /* RICEZIONE DI "OK" (punto 4) */
    fromSize = sizeof(fromAddr);
    recvMsgSize = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                           (struct sockaddr *) &fromAddr, &fromSize);
    if (recvMsgSize < 0) {
        ErrorHandler("recvfrom() fallita\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    buffer[recvMsgSize] = '\0';
    printf("Ricevuto dal server: %s\n", buffer);

    /* INVIO DELLE STRINGHE (punti 5-8) */
    while (1) {
        printf("Inserisci una stringa alfanumerica (invio per terminare): ");
        leggiRiga(buffer, BUFFER_SIZE);

        /* stringa vuota: il client termina (punto 8) */
        if (strlen(buffer) == 0) {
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
        buffer[recvMsgSize] = '\0';

        /* visualizzo ogni vocale maiuscola ricevuta (punto 7) */
        printf("Vocali maiuscole ricevute: ");
        for (i = 0; buffer[i] != '\0'; i++) {
            if (buffer[i] == 'A' || buffer[i] == 'E' || buffer[i] == 'I'
                    || buffer[i] == 'O' || buffer[i] == 'U') {
                printf("%c ", buffer[i]);
            }
        }
        printf("\n");
    }

    /* CHIUSURA DELLA SOCKET */
    closesocket(sock);
    ClearWinSock();
    return EXIT_SUCCESS;
}
