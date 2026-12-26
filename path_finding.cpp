#include "path_finding.h"
#include<queue>
using namespace std;

vector<cell> Pathfinding::findPath(
    const Dungeon& d, cell s, cell e) {

    vector<cell> path;

    if (!d.isWalkable(s.r, s.c) ||
        !d.isWalkable(e.r, e.c))
        return path;

    int row = d.getRows();
    int col = d.getCols();

    vector<vector<int>> vis(row, vector<int>(col, 0));

    vector<vector<cell>> par(
        row, vector<cell>(col, {-1, -1}));

    int xi[] = {-1, 0, 1, 0};
    int yi[] = {0, 1, 0, -1};

    queue<cell> q;

    q.push(s);
    vis[s.r][s.c] = 1;

    while (!q.empty()) {
        cell cur = q.front();
        q.pop();

        if (cur.r == e.r && cur.c == e.c) {
            cell p = e;

            while (!(p.r == s.r && p.c == s.c)) {
                path.push_back(p);
                p = par[p.r][p.c];
            }

            path.push_back(s);

            int i = 0;
            int j = path.size() - 1;

            while (i < j) {
                cell temp = path[i];
                path[i] = path[j];
                path[j] = temp;

                i++;
                j--;
            }

            return path;
        }

        for (int i = 0; i < 4; i++) {
            int nr = cur.r + xi[i];
            int nc = cur.c + yi[i];

            if (!d.isWalkable(nr, nc))
                continue;

            if (vis[nr][nc])
                continue;

            vis[nr][nc] = 1;
            par[nr][nc] = cur;

            q.push({nr, nc});
        }
    }

    return path;
}

bool Pathfinding::bfs(
    const Dungeon& d, cell s, cell e) {

    return !findPath(d, s, e).empty();
}

vector<vector<int>> Pathfinding::distances(
    const Dungeon& d, cell s) {

    int row = d.getRows();
    int col = d.getCols();

    vector<vector<int>> dist(
        row, vector<int>(col, -1));

    if (!d.isWalkable(s.r, s.c))
        return dist;

    int xi[] = {-1, 0, 1, 0};
    int yi[] = {0, 1, 0, -1};

    queue<cell> q;

    q.push(s);
    dist[s.r][s.c] = 0;

    while (!q.empty()) {
        cell cur = q.front();
        q.pop();

        for (int i = 0; i < 4; i++) {
            int nr = cur.r + xi[i];
            int nc = cur.c + yi[i];

            if (!d.isWalkable(nr, nc))
                continue;

            if (dist[nr][nc] != -1)
                continue;

            dist[nr][nc] = dist[cur.r][cur.c] + 1;

            q.push({nr, nc});
        }
    }

    return dist;
}

bool Pathfinding::allReachable(
    const Dungeon& d, cell s) {

    if (!d.isWalkable(s.r, s.c))
        return false;

    vector<vector<int>> dist = distances(d, s);

    for (int i = 0; i < d.getRows(); i++) {
        for (int j = 0; j < d.getCols(); j++) {
            if (d.isWalkable(i, j) && dist[i][j] == -1)
                return false;
        }
    }

    return true;
}