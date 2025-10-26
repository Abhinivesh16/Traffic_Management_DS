#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>
#include <time.h>

#define MAX_LOCATIONS 20
#define INF INT_MAX
#define MAX_NAME 50

// ===== COLOR CODES (for pretty terminal output) =====
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

// ====== STRUCTURES ======
typedef struct {
    char name[MAX_NAME];
    int id;
} Location;

typedef struct {
    int vertices;
    int adjMatrix[MAX_LOCATIONS][MAX_LOCATIONS];
    int trafficMatrix[MAX_LOCATIONS][MAX_LOCATIONS];
    Location locations[MAX_LOCATIONS];
} CityGraph;

// ====== FUNCTION DECLARATIONS ======
void initializeGraph(CityGraph *graph, int vertices);
void addLocation(CityGraph *graph, int id, const char *name);
void addRoad(CityGraph *graph, int src, int dest, int distance, int traffic);
void displayMenu();
void displayCityMap(CityGraph *graph);
void displayTrafficStatus(CityGraph *graph);
void dijkstra(CityGraph *graph, int src, int dest);
int calculateEffectiveDistance(int distance, int traffic);
int getLocationId(CityGraph *graph, const char *name);
void optimizeTrafficSignals(CityGraph *graph);
void simulateTraffic(CityGraph *graph);
void saveCityData(CityGraph *graph);
void loadCityData(CityGraph *graph);

// ====== INITIALIZATION ======
void initializeGraph(CityGraph *graph, int vertices) {
    graph->vertices = vertices;
    for (int i = 0; i < vertices; i++) {
        for (int j = 0; j < vertices; j++) {
            graph->adjMatrix[i][j] = 0;
            graph->trafficMatrix[i][j] = 0;
        }
        graph->locations[i].id = -1;
        strcpy(graph->locations[i].name, "");
    }
}

// ====== ADDING DATA ======
void addLocation(CityGraph *graph, int id, const char *name) {
    if (id >= 0 && id < graph->vertices) {
        strcpy(graph->locations[id].name, name);
        graph->locations[id].id = id;
    }
}

void addRoad(CityGraph *graph, int src, int dest, int distance, int traffic) {
    graph->adjMatrix[src][dest] = distance;
    graph->adjMatrix[dest][src] = distance;
    graph->trafficMatrix[src][dest] = traffic;
    graph->trafficMatrix[dest][src] = traffic;
}

// ====== PERSISTENCE ======
void saveCityData(CityGraph *graph) {
    FILE *f = fopen("city_data.txt", "w");
    if (!f) return;
    for (int i = 0; i < graph->vertices; i++) {
        for (int j = 0; j < graph->vertices; j++) {
            fprintf(f, "%d ", graph->trafficMatrix[i][j]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
    printf(GREEN "\n✓ City traffic data saved successfully!\n" RESET);
}

void loadCityData(CityGraph *graph) {
    FILE *f = fopen("city_data.txt", "r");
    if (!f) return;
    for (int i = 0; i < graph->vertices; i++) {
        for (int j = 0; j < graph->vertices; j++) {
            fscanf(f, "%d", &graph->trafficMatrix[i][j]);
        }
    }
    fclose(f);
    printf(CYAN "\n✓ Previous traffic data loaded.\n" RESET);
}

// ====== CALCULATIONS ======
int calculateEffectiveDistance(int distance, int traffic) {
    if (distance == 0) return 0;
    return distance + (distance * traffic) / 10;
}

// ====== VISUALIZATIONS ======
void displayCityMap(CityGraph *graph) {
    printf("\n" BLUE "========== SMART CITY MAP ==========\n" RESET);
    for (int i = 0; i < graph->vertices; i++) {
        printf("%d. %s\n", i, graph->locations[i].name);
    }
    printf("\nRoad Network:\n");
    for (int i = 0; i < graph->vertices; i++) {
        for (int j = i + 1; j < graph->vertices; j++) {
            if (graph->adjMatrix[i][j] > 0) {
                printf("%s <--> %s [%d km, Traffic: %d/10]\n",
                       graph->locations[i].name,
                       graph->locations[j].name,
                       graph->adjMatrix[i][j],
                       graph->trafficMatrix[i][j]);
            }
        }
    }
    printf(BLUE "=====================================\n" RESET);
}

void displayTrafficStatus(CityGraph *graph) {
    printf("\n" CYAN "========== TRAFFIC STATUS ==========\n" RESET);
    int totalRoads = 0, congestedRoads = 0;
    for (int i = 0; i < graph->vertices; i++) {
        for (int j = i + 1; j < graph->vertices; j++) {
            if (graph->adjMatrix[i][j] > 0) {
                totalRoads++;
                int t = graph->trafficMatrix[i][j];
                printf("%s <-> %s: [", graph->locations[i].name, graph->locations[j].name);
                for (int k = 0; k < 10; k++) printf(k < t ? "■" : "□");
                printf("] %d/10", t);
                if (t >= 7) { printf(RED " ⚠ CONGESTED\n" RESET); congestedRoads++; }
                else if (t >= 4) printf(YELLOW " ⚡ MODERATE\n" RESET);
                else printf(GREEN " ✓ CLEAR\n" RESET);
            }
        }
    }
    printf("\nSummary: Total Roads: %d, Congested: %d (%.1f%%)\n",
           totalRoads, congestedRoads,
           totalRoads ? (congestedRoads * 100.0 / totalRoads) : 0);
}

// ====== ROUTE OPTIMIZATION ======
void dijkstra(CityGraph *graph, int src, int dest) {
    int dist[MAX_LOCATIONS], parent[MAX_LOCATIONS];
    bool visited[MAX_LOCATIONS] = {false};

    for (int i = 0; i < graph->vertices; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }
    dist[src] = 0;

    for (int c = 0; c < graph->vertices - 1; c++) {
        int u = -1, min = INF;
        for (int v = 0; v < graph->vertices; v++)
            if (!visited[v] && dist[v] < min) min = dist[v], u = v;
        if (u == -1) break;
        visited[u] = true;

        for (int v = 0; v < graph->vertices; v++) {
            if (graph->adjMatrix[u][v] > 0 && !visited[v]) {
                int eff = calculateEffectiveDistance(graph->adjMatrix[u][v], graph->trafficMatrix[u][v]);
                if (dist[u] + eff < dist[v]) {
                    dist[v] = dist[u] + eff;
                    parent[v] = u;
                }
            }
        }
    }

    if (dist[dest] == INF) {
        printf(RED "\nNo route found!\n" RESET);
        return;
    }

    printf(GREEN "\n========== OPTIMAL ROUTE ==========\n" RESET);
    printf("From: %s → To: %s\n", graph->locations[src].name, graph->locations[dest].name);
    printf("Effective Distance: %d km\n", dist[dest]);

    // Reconstruct path
    int path[MAX_LOCATIONS], len = 0;
    for (int i = dest; i != -1; i = parent[i]) path[len++] = i;

    printf("Route: ");
    for (int i = len - 1; i >= 0; i--) {
        printf("%s", graph->locations[path[i]].name);
        if (i > 0) printf(" -> ");
    }
    printf("\n");

    // Details
    int actual = 0;
    for (int i = len - 1; i > 0; i--) {
        int f = path[i], t = path[i - 1];
        actual += graph->adjMatrix[f][t];
    }
    printf("Actual Distance: %d km | Congestion Impact: %.1f%%\n",
           actual, ((dist[dest] - actual) * 100.0) / actual);
}

// ====== TRAFFIC SIGNAL OPTIMIZATION ======
void optimizeTrafficSignals(CityGraph *graph) {
    printf("\n" YELLOW "========== SIGNAL OPTIMIZATION ==========\n" RESET);
    for (int i = 0; i < graph->vertices; i++) {
        int sum = 0, count = 0;
        for (int j = 0; j < graph->vertices; j++)
            if (graph->adjMatrix[i][j] > 0) { sum += graph->trafficMatrix[i][j]; count++; }
        if (count > 0) {
            int avg = sum / count;
            int green = 30 + avg * 5;
            printf("%s: Avg Traffic %d/10 → Green Light: %d sec", graph->locations[i].name, avg, green);
            if (avg >= 7) printf(RED " ⚠ Priority Zone\n" RESET);
            else printf("\n");
        }
    }
}

// ====== SIMULATION ======
void simulateTraffic(CityGraph *graph) {
    srand(time(0));
    for (int i = 0; i < graph->vertices; i++)
        for (int j = i + 1; j < graph->vertices; j++)
            if (graph->adjMatrix[i][j] > 0) {
                int delta = (rand() % 3) - 1; // -1, 0, +1
                int newT = graph->trafficMatrix[i][j] + delta;
                if (newT < 0) newT = 0;
                if (newT > 10) newT = 10;
                graph->trafficMatrix[i][j] = graph->trafficMatrix[j][i] = newT;
            }
    printf(CYAN "\nTraffic simulation complete (1 hour advanced)\n" RESET);
}

// ====== HELPERS ======
int getLocationId(CityGraph *graph, const char *name) {
    for (int i = 0; i < graph->vertices; i++)
        if (strcasecmp(name, graph->locations[i].name) == 0) return i;
    return -1;
}

void displayMenu() {
    printf("\n╔═══════════════════════════════════════════════╗\n");
    printf("║   SMART CITY TRAFFIC MANAGEMENT SYSTEM       ║\n");
    printf("║   SDG 11: Sustainable Cities & Communities   ║\n");
    printf("╚═══════════════════════════════════════════════╝\n");
    printf("1. View City Map\n2. Find Optimal Route\n3. View Traffic Status\n");
    printf("4. Optimize Traffic Signals\n5. Simulate Traffic Hour\n");
    printf("6. Save Data\n7. Exit\n");
    printf("Enter choice: ");
}

// ====== MAIN FUNCTION ======
int main() {
    CityGraph city;
    initializeGraph(&city, 10);

    // Load previous traffic data
    addLocation(&city, 0, "Central Station");
    addLocation(&city, 1, "Hospital");
    addLocation(&city, 2, "University");
    addLocation(&city, 3, "Shopping Mall");
    addLocation(&city, 4, "Airport");
    addLocation(&city, 5, "Stadium");
    addLocation(&city, 6, "Park");
    addLocation(&city, 7, "Business District");
    addLocation(&city, 8, "Residential Area");
    addLocation(&city, 9, "Industrial Zone");

    addRoad(&city, 0, 1, 5, 3);
    addRoad(&city, 0, 2, 8, 6);
    addRoad(&city, 0, 7, 4, 8);
    addRoad(&city, 1, 2, 6, 4);
    addRoad(&city, 1, 8, 7, 2);
    addRoad(&city, 2, 3, 5, 5);
    addRoad(&city, 3, 4, 15, 7);
    addRoad(&city, 3, 5, 10, 6);
    addRoad(&city, 4, 9, 12, 4);
    addRoad(&city, 5, 6, 3, 2);
    addRoad(&city, 6, 8, 5, 3);
    addRoad(&city, 7, 9, 10, 9);
    addRoad(&city, 8, 9, 8, 5);
    addRoad(&city, 2, 6, 7, 4);
    addRoad(&city, 7, 3, 6, 7);

    loadCityData(&city);

    int choice;
    char srcName[MAX_NAME], destName[MAX_NAME];
    while (1) {
        displayMenu();
        scanf("%d", &choice);
        getchar();

        if (choice == 1) displayCityMap(&city);
        else if (choice == 2) {
            printf("\nEnter source: "); fgets(srcName, MAX_NAME, stdin);
            srcName[strcspn(srcName, "\n")] = 0;
            printf("Enter destination: "); fgets(destName, MAX_NAME, stdin);
            destName[strcspn(destName, "\n")] = 0;
            int src = getLocationId(&city, srcName);
            int dest = getLocationId(&city, destName);
            if (src == -1 || dest == -1) printf(RED "Invalid location name!\n" RESET);
            else dijkstra(&city, src, dest);
        }
        else if (choice == 3) displayTrafficStatus(&city);
        else if (choice == 4) optimizeTrafficSignals(&city);
        else if (choice == 5) simulateTraffic(&city);
        else if (choice == 6) saveCityData(&city);
        else if (choice == 7) {
            printf(GREEN "\nThank you for using Smart City Traffic Management!\n" RESET);
            printf("🌍 Contributing to SDG 11: Sustainable Cities & Communities\n");
            break;
        } else printf(RED "Invalid choice!\n" RESET);
    }
    return 0;
}
