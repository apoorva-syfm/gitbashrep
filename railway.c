
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SEATS 9       // 3 seats each for Lower, Middle, and Upper berths
#define MAX_WAIT 4        // Maximum waiting list capacity
#define MAX_CANCEL 30     // Maximum cancelled ticket records

// Structure to store passenger, ticket, and berth details
typedef struct {
    int ticketId;
    char name[50];
    int age;
    char gender[10];      // "Male", "Female", "Other"
    int seatNo;           // 1 to 9 for confirmed, 0 for waiting/cancelled
    char berth[15];       // "Lower", "Middle", "Upper", or "N/A"
    char status[15];      // "Confirmed", "Waiting", or "Cancelled"
} Ticket;

// Global Data Structures
Ticket confirmed[MAX_SEATS];
int seatBooked[MAX_SEATS] = {0};

// Circular Queue for Waiting List
Ticket waitingQueue[MAX_WAIT];
int front = -1, rear = -1;

// Array for Cancelled Tickets
Ticket cancelled[MAX_CANCEL];
int cancelCount = 0;

int nextTicketId = 101;

// Helper to map seat index (0-8) to berth type (3 per berth)
const char* getBerthType(int index) {
    if (index % 3 == 0) return "Lower";   // Seats 1, 4, 7
    if (index % 3 == 1) return "Middle";  // Seats 2, 5, 8
    return "Upper";                       // Seats 3, 6, 9
}

// --- Queue Helper Functions ---
int isWaitFull() {
    return (front == (rear + 1) % MAX_WAIT);
}

int isWaitEmpty() {
    return (front == -1);
}

void enqueueWait(Ticket t) {
    if (isWaitFull()) {
        printf("\n[Error] Waiting list is full! Cannot book ticket.\n");
        return;
    }
    if (isWaitEmpty()) {
        front = rear = 0;
    } else {
        rear = (rear + 1) % MAX_WAIT;
    }
    waitingQueue[rear] = t;
    printf("\n[Waiting] All 9 berths are full. Added to Waiting List. Ticket ID: %d\n", t.ticketId);
}

Ticket dequeueWait() {
    Ticket t = waitingQueue[front];
    if (front == rear) {
        front = rear = -1;
    } else {
        front = (front + 1) % MAX_WAIT;
    }
    return t;
}

// --- Helper: Display Available Berths (3 per type) ---
void showAvailableBerths() {
    int lowerCount = 0, middleCount = 0, upperCount = 0;

    for (int i = 0; i < MAX_SEATS; i++) {
        if (seatBooked[i] == 0) {
            if (i % 3 == 0) lowerCount++;
            else if (i % 3 == 1) middleCount++;
            else upperCount++;
        }
    }

    printf("\n--- Berth Availability Summary ---\n");
    printf("Lower Berths  : %d / 3 available (Seats: ", lowerCount);
    for (int i = 0; i < MAX_SEATS; i += 3) if (!seatBooked[i]) printf("%d ", i + 1);
    printf(")\n");

    printf("Middle Berths : %d / 3 available (Seats: ", middleCount);
    for (int i = 1; i < MAX_SEATS; i += 3) if (!seatBooked[i]) printf("%d ", i + 1);
    printf(")\n");

    printf("Upper Berths  : %d / 3 available (Seats: ", upperCount);
    for (int i = 2; i < MAX_SEATS; i += 3) if (!seatBooked[i]) printf("%d ", i + 1);
    printf(")\n");
    printf("----------------------------------\n");
}

// --- Core System Functions ---

// 1. Book Ticket with Gender & Berth Preference
void bookTicket() {
    int anyFreeSeat = -1;
    for (int i = 0; i < MAX_SEATS; i++) {
        if (seatBooked[i] == 0) {
            anyFreeSeat = i;
            break;
        }
    }

    if (anyFreeSeat == -1 && isWaitFull()) {
        printf("\n[Full] Regret! All 9 confirmed berths and waiting list slots are full.\n");
        return;
    }

    Ticket t;
    t.ticketId = nextTicketId++;

    printf("Enter Passenger Name: ");
    scanf(" %[^\n]", t.name);
    printf("Enter Passenger Age: ");
    scanf("%d", &t.age);
    printf("Enter Gender (Male/Female/Other): ");
    scanf("%9s", t.gender);

    if (anyFreeSeat != -1) {
        showAvailableBerths();
        int pref;
        printf("Select Berth Preference (1. Lower  2. Middle  3. Upper): ");
        scanf("%d", &pref);

        int chosenIndex = -1;
        if (pref >= 1 && pref <= 3) {
            const char *wanted = (pref == 1) ? "Lower" : (pref == 2) ? "Middle" : "Upper";
            for (int i = 0; i < MAX_SEATS; i++) {
                if (seatBooked[i] == 0 && strcmp(getBerthType(i), wanted) == 0) {
                    chosenIndex = i;
                    break;
                }
            }
        }

        // Fallback if all 3 seats of the preferred berth are already taken
        if (chosenIndex == -1) {
            chosenIndex = anyFreeSeat;
            printf("[Note] Preferred berth is full (0/3 available). Allocating next available berth.\n");
        }

        seatBooked[chosenIndex] = 1;
        t.seatNo = chosenIndex + 1;
        strcpy(t.berth, getBerthType(chosenIndex));
        strcpy(t.status, "Confirmed");
        confirmed[chosenIndex] = t;

        printf("\n[Confirmed] Ticket ID: %d | Seat: %d (%s Berth)\n",
               t.ticketId, t.seatNo, t.berth);
    } else {
        t.seatNo = 0;
        strcpy(t.berth, "N/A");
        strcpy(t.status, "Waiting");
        enqueueWait(t);
    }
}

// 2. Cancel Ticket & Reallocate Seat + Berth
void cancelTicket() {
    int id, foundIndex = -1;
    printf("Enter Confirmed Ticket ID to cancel: ");
    scanf("%d", &id);

    for (int i = 0; i < MAX_SEATS; i++) {
        if (seatBooked[i] == 1 && confirmed[i].ticketId == id) {
            foundIndex = i;
            break;
        }
    }

    if (foundIndex == -1) {
        printf("\n[Error] Confirmed Ticket ID %d not found!\n", id);
        return;
    }

    // Archive cancelled ticket
    Ticket cancelledTicket = confirmed[foundIndex];
    int releasedSeat = cancelledTicket.seatNo;
    char releasedBerth[15];
    strcpy(releasedBerth, cancelledTicket.berth);

    cancelledTicket.seatNo = 0;
    strcpy(cancelledTicket.berth, "N/A");
    strcpy(cancelledTicket.status, "Cancelled");
    if (cancelCount < MAX_CANCEL) {
        cancelled[cancelCount++] = cancelledTicket;
    }

    printf("\n[Cancelled] Ticket ID %d (%s) cancelled. Seat %d (%s Berth) released.\n",
           cancelledTicket.ticketId, cancelledTicket.name, releasedSeat, releasedBerth);

    // Promote from waiting list if available
    if (!isWaitEmpty()) {
        Ticket promoted = dequeueWait();
        promoted.seatNo = releasedSeat;
        strcpy(promoted.berth, releasedBerth);
        strcpy(promoted.status, "Confirmed");
        confirmed[foundIndex] = promoted;

        printf("[Reallocated] Waiting Ticket ID %d (%s) promoted to Seat %d (%s Berth)!\n",
               promoted.ticketId, promoted.name, releasedSeat, releasedBerth);
    } else {
        seatBooked[foundIndex] = 0;
    }
}

// 3. Display All Ticket Statuses & Current Berth Availability
void displayAll() {
    showAvailableBerths();

    printf("\n==================== CONFIRMED TICKETS ====================\n");
    int hasConfirmed = 0;
    for (int i = 0; i < MAX_SEATS; i++) {
        if (seatBooked[i] == 1) {
            printf("ID: %d | %-14s | Age: %-2d | %-6s | Seat: %d (%s)\n",
                   confirmed[i].ticketId, confirmed[i].name, confirmed[i].age,
                   confirmed[i].gender, confirmed[i].seatNo, confirmed[i].berth);
            hasConfirmed = 1;
        }
    }
    if (!hasConfirmed) printf("No confirmed tickets.\n");

    printf("\n==================== WAITING LIST (FIFO) ===================\n");
    if (isWaitEmpty()) {
        printf("Waiting list is empty.\n");
    } else {
        int i = front;
        while (1) {
            printf("ID: %d | %-14s | Age: %-2d | %-6s | Status: %s\n",
                   waitingQueue[i].ticketId, waitingQueue[i].name, waitingQueue[i].age,
                   waitingQueue[i].gender, waitingQueue[i].status);
            if (i == rear) break;
            i = (i + 1) % MAX_WAIT;
        }
    }

    printf("\n==================== CANCELLED TICKETS ====================\n");
    if (cancelCount == 0) {
        printf("No cancelled tickets.\n");
    } else {
        for (int i = 0; i < cancelCount; i++) {
            printf("ID: %d | %-14s | Age: %-2d | %-6s | Status: %s\n",
                   cancelled[i].ticketId, cancelled[i].name, cancelled[i].age,
                   cancelled[i].gender, cancelled[i].status);
        }
    }
    printf("===========================================================\n");
}

// --- Main Menu ---
int main() {
    int ch;
    while (1) {
        printf("\n--- Railway Reservation System (9 Berths) ---\n");
        printf("1. Book Ticket\n");
        printf("2. Cancel Confirmed Ticket\n");
        printf("3. Check Available Berths\n");
        printf("4. Display All Tickets\n");
        printf("5. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &ch) != 1) {
            while (getchar() != '\n');
            printf("Invalid input! Please enter a number.\n");
            continue;
        }

        switch (ch) {
            case 1: bookTicket(); break;
            case 2: cancelTicket(); break;
            case 3: showAvailableBerths(); break;
            case 4: displayAll(); break;
            case 5: exit(0);
            default: printf("Invalid choice! Try again.\n");
        }
    }
    return 0;
}
