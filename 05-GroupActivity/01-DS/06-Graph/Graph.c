#include <stdio.h>
#include <stdlib.h>

// Define the structure for an adjacency list node
struct AdjListNode {
    int iDest;
    struct AdjListNode* pNext;
};

// Define the structure for an adjacency list
struct AdjList {
    struct AdjListNode* pHead;
};

// Define the structure for a graph
struct Graph {
    int V;
    struct AdjList* pArray;
};

// Function to create a new adjacency list node
struct AdjListNode* newAdjListNode(int iDest)
{
    struct AdjListNode* newNode = (struct AdjListNode*)malloc(sizeof(struct AdjListNode));
    newNode->iDest = iDest;
    newNode->pNext = NULL;
    return newNode;
}

// Function to create a graph of V vertices
struct Graph* createGraph(int V)
{
    struct Graph* graph = (struct Graph*)malloc(sizeof(struct Graph));
    graph->V = V;
    graph->pArray = (struct AdjList*)malloc(V * sizeof(struct AdjList));
    for (int i = 0; i < V; ++i)
        graph->pArray[i].pHead = NULL;
    return graph;
}

// Function to add an edge to an undirected graph
void addEdge(struct Graph* graph, int src, int iDest)
{
    // Add an edge from src to iDest
    struct AdjListNode* newNode = newAdjListNode(iDest);
    newNode->pNext = graph->pArray[src].pHead;
    graph->pArray[src].pHead = newNode;

    // Since graph is undirected, add an edge from iDest to
    // src also
    newNode = newAdjListNode(src);
    newNode->pNext = graph->pArray[iDest].pHead;
    graph->pArray[iDest].pHead = newNode;
}

// Function to delete an edge from an undirected graph
void deleteEdge(struct Graph* graph, int src, int iDest)
{
    struct AdjListNode* temp = graph->pArray[src].pHead;
    struct AdjListNode* prev = NULL;

    // Find and remove the node from the adjacency list of
    // src
    while (temp != NULL && temp->iDest != iDest) {
        prev = temp;
        temp = temp->pNext;
    }
    if (temp != NULL) {
        if (prev != NULL)
            prev->pNext = temp->pNext;
        else
            graph->pArray[src].pHead = temp->pNext;
        free(temp);
    }

    // Since graph is undirected, remove the src from iDest's
    // list
    temp = graph->pArray[iDest].pHead;
    prev = NULL;
    while (temp != NULL && temp->iDest != src) {
        prev = temp;
        temp = temp->pNext;
    }
    if (temp != NULL) {
        if (prev != NULL)
            prev->pNext = temp->pNext;
        else
            graph->pArray[iDest].pHead = temp->pNext;
        free(temp);
    }
}

// Function to search an edge in the graph
int searchEdge(struct Graph* graph, int src, int iDest)
{
    struct AdjListNode* temp = graph->pArray[src].pHead;
    while (temp != NULL) {
        if (temp->iDest == iDest)
            return 1; // Found
        temp = temp->pNext;
    }
    return 0; // Not Found
}

// A utility function used by DFS
void DFSUtil(int v, int visited[], struct Graph* graph)
{
    visited[v] = 1;
    printf("%d ", v);

    struct AdjListNode* temp = graph->pArray[v].pHead;
    while (temp) {
        int adjVertex = temp->iDest;
        if (!visited[adjVertex])
            DFSUtil(adjVertex, visited, graph);
        temp = temp->pNext;
    }
}

// Function to perform DFS on the graph
void DFS(struct Graph* graph, int startVertex)
{
    int* visited = (int*)malloc(graph->V * sizeof(int));
    for (int i = 0; i < graph->V; i++)
        visited[i] = 0;

    DFSUtil(startVertex, visited, graph);
    free(visited);
}

// Function to perform BFS on the graph
void BFS(struct Graph* graph, int startVertex)
{
    int* visited = (int*)malloc(graph->V * sizeof(int));
    for (int i = 0; i < graph->V; i++)
        visited[i] = 0;

    int* queue = (int*)malloc(graph->V * sizeof(int));
    int front = 0;
    int rear = 0;

    visited[startVertex] = 1;
    queue[rear++] = startVertex;

    while (front < rear) {
        int currentVertex = queue[front++];
        printf("%d ", currentVertex);

        struct AdjListNode* temp = graph->pArray[currentVertex].pHead;
        while (temp) {
            int adjVertex = temp->iDest;
            if (!visited[adjVertex]) {
                visited[adjVertex] = 1;
                queue[rear++] = adjVertex;
            }
            temp = temp->pNext;
        }
    }

    free(queue);
    free(visited);
}

int main()
{
    // Create the graph given in above figure
    int V = 5;
    struct Graph* graph = createGraph(V);
    addEdge(graph, 0, 1);
    addEdge(graph, 0, 4);
    addEdge(graph, 1, 2);
    addEdge(graph, 1, 3);
    addEdge(graph, 1, 4);
    addEdge(graph, 2, 3);
    addEdge(graph, 3, 4);

    printf("Following is Depth First Traversal (starting "
           "from vertex 0)\n");
    DFS(graph, 0);

    printf("\nFollowing is Breadth First Traversal "
           "(starting from vertex 0)\n");
    BFS(graph, 0);

    printf("\nSearching for edge 1-3: %s\n",
           searchEdge(graph, 1, 3) ? "Found" : "Not Found");
    deleteEdge(graph, 1, 3);

    printf("Searching for edge 1-3 after deletion: %s\n",
           searchEdge(graph, 1, 3) ? "Found" : "Not Found");

    return 0;
}