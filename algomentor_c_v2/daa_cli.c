#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

/* 1. Master Theorem Solver */
static void run_master_solver(void) {
    int a, b;
    double k;
    printf("\n--- Master Theorem Solver: T(n) = a*T(n/b) + Theta(n^k) ---\n");
    printf("Enter a (>=1), b (>1), k (e.g., 4 2 2): ");
    if (scanf("%d %d %lf", &a, &b, &k) != 3 || a < 1 || b <= 1) {
        printf("Invalid parameters.\n");
        return;
    }
    double crit = log((double)a) / log((double)b);
    printf("Critical exponent log_%d(%d) = %.4f vs k = %g\n", b, a, crit, k);
    if (crit > k + 1e-9)
        printf("Case 1 (Leaf-Heavy): T(n) = Theta(n^%.4f)\n", crit);
    else if (fabs(crit - k) <= 1e-9)
        printf("Case 2 (Balanced):   T(n) = Theta(n^%g log n)\n", k);
    else
        printf("Case 3 (Root-Heavy): T(n) = Theta(n^%g)\n", k);
}

/* 2. Merge Sort + Inversion Count */
static long long merge_inv(int *a, int *tmp, int l, int m, int r) {
    int i = l, j = m + 1, k = l;
    long long inv = 0;
    while (i <= m && j <= r) {
        if (a[i] <= a[j]) tmp[k++] = a[i++];
        else { tmp[k++] = a[j++]; inv += (m - i + 1); }
    }
    while (i <= m) tmp[k++] = a[i++];
    while (j <= r) tmp[k++] = a[j++];
    for (i = l; i <= r; i++) a[i] = tmp[i];
    return inv;
}

static long long merge_sort(int *a, int *tmp, int l, int r) {
    if (l >= r) return 0;
    int m = l + (r - l) / 2;
    return merge_sort(a, tmp, l, m) + merge_sort(a, tmp, m + 1, r) + merge_inv(a, tmp, l, m, r);
}

static void demo_merge_sort(void) {
    int arr[] = {38, 27, 43, 3, 9, 82, 10};
    int n = 7, tmp[7];
    printf("\n--- Merge Sort & Inversion Count [Theta(n log n)] ---\n");
    printf("Input:  ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    long long inv = merge_sort(arr, tmp, 0, n - 1);
    printf("\nSorted: ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\nTotal Inversions: %lld\n", inv);
}

/* 3. 0/1 Knapsack Dynamic Programming */
static void demo_knapsack_01(void) {
    int wt[] = {2, 1, 3, 2};
    int val[] = {12, 10, 20, 15};
    int n = 4, W = 5;
    int dp[5][6] = {{0}};
    for (int i = 1; i <= n; i++) {
        for (int w = 0; w <= W; w++) {
            if (wt[i - 1] <= w) {
                int take = val[i - 1] + dp[i - 1][w - wt[i - 1]];
                int skip = dp[i - 1][w];
                dp[i][w] = (take > skip) ? take : skip;
            } else {
                dp[i][w] = dp[i - 1][w];
            }
        }
    }
    printf("\n--- 0/1 Knapsack Dynamic Programming [Theta(n*W)] ---\n");
    printf("Items (wt, val): (2,12), (1,10), (3,20), (2,15) | Capacity W = %d\n", W);
    printf("Optimal Profit = %d\n", dp[n][W]);
}

/* 4. Dijkstra's Shortest Path */
static void demo_dijkstra(void) {
    int V = 5;
    int g[5][5] = {
        {0, 10, 0, 5, 0},
        {0, 0, 1, 2, 0},
        {0, 0, 0, 0, 4},
        {0, 3, 9, 0, 2},
        {7, 0, 6, 0, 0}
    };
    int dist[5], vis[5] = {0};
    for (int i = 0; i < V; i++) dist[i] = INT_MAX;
    dist[0] = 0;

    for (int c = 0; c < V - 1; c++) {
        int u = -1;
        for (int i = 0; i < V; i++)
            if (!vis[i] && (u == -1 || dist[i] < dist[u])) u = i;
        vis[u] = 1;
        for (int v = 0; v < V; v++)
            if (!vis[v] && g[u][v] && dist[u] != INT_MAX && dist[u] + g[u][v] < dist[v])
                dist[v] = dist[u] + g[u][v];
    }
    printf("\n--- Dijkstra's Single-Source Shortest Paths from Vertex 0 ---\n");
    for (int i = 0; i < V; i++) printf("Vertex %d -> Distance = %d\n", i, dist[i]);
}

/* 5. KMP Pattern Matching */
static void demo_kmp(void) {
    const char *txt = "ABABDABACDABABCABAB";
    const char *pat = "ABABCABAB";
    int n = (int)strlen(txt), m = (int)strlen(pat);
    int lps[32] = {0}, len = 0, i = 1;
    while (i < m) {
        if (pat[i] == pat[len]) lps[i++] = ++len;
        else if (len) len = lps[len - 1];
        else lps[i++] = 0;
    }
    printf("\n--- KMP String Matching [Theta(n + m)] ---\n");
    printf("Text: %s\nPattern: %s\n", txt, pat);
    int j = 0; i = 0;
    while (i < n) {
        if (pat[j] == txt[i]) { i++; j++; }
        if (j == m) { printf("Match found at index: %d\n", i - j); j = lps[j - 1]; }
        else if (i < n && pat[j] != txt[i]) { if (j) j = lps[j - 1]; else i++; }
    }
}

int main(void) {
    int choice = 0;
    while (1) {
        printf("\n====================================================\n");
        printf(" ALGO.NOIR — Interactive C DAA Lab & Algorithm Suite\n");
        printf("====================================================\n");
        printf("1. Master Theorem Symbolic Solver\n");
        printf("2. Merge Sort & Inversion Counter [Theta(n log n)]\n");
        printf("3. 0/1 Knapsack Dynamic Programming [Theta(n*W)]\n");
        printf("4. Dijkstra's Shortest Path [O(V^2)]\n");
        printf("5. KMP Linear String Matching [Theta(n + m)]\n");
        printf("0. Exit\n");
        printf("Select option: ");
        if (scanf("%d", &choice) != 1 || choice == 0) break;
        switch (choice) {
            case 1: run_master_solver(); break;
            case 2: demo_merge_sort(); break;
            case 3: demo_knapsack_01(); break;
            case 4: demo_dijkstra(); break;
            case 5: demo_kmp(); break;
            default: printf("Invalid option.\n");
        }
    }
    return 0;
}
