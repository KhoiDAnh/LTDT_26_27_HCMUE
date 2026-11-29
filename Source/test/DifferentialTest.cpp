
#include "DifferentialTest.h"

#include "Dijkstra.h"
#include "Graph.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

namespace testing {

    namespace {

        using Cost = dijkstra::Cost;

        constexpr Cost INF = std::numeric_limits<Cost>::max() / 4;
        constexpr int NUMBER_OF_TESTS = 1000;

        // Bellman-Ford doc lap de tinh chi phi ngan nhat tu start.
        std::vector<Cost> bellmanFord(const graph::Graph& g, int start)
        {
            const int n = g.numVertices();
            std::vector<Cost> dist(n, INF);

            dist[start] = 0;

            for (int i = 0; i < n - 1; ++i)
            {
                bool changed = false;

                for (int u = 0; u < n; ++u)
                {
                    if (dist[u] == INF)
                        continue;

                    for (const auto& edge : g.neighbors(u))
                    {
                        Cost candidate = dist[u] + edge.weight;

                        if (candidate < dist[edge.to])
                        {
                            dist[edge.to] = candidate;
                            changed = true;
                        }
                    }
                }

                if (!changed)
                    break;
            }

            return dist;
        }

        // Tim chi phi nho nhat den mot trong cac target.
        Cost expectedCost(
            const std::vector<Cost>& dist,
            const std::vector<int>& targets)
        {
            Cost best = INF;

            for (int target : targets)
                best = std::min(best, dist[target]);

            return best;
        }

        // Kiem tra duong di Dijkstra tra ve co hop le khong.
        bool validatePath(
            const graph::Graph& g,
            const dijkstra::Result& result,
            int start,
            const std::vector<int>& targets)
        {
            const auto& path = result.path;

            if (path.empty() || path.front() != start)
                return false;

            if (std::find(targets.begin(), targets.end(), path.back())
                == targets.end())
                return false;

            Cost pathCost = 0;

            for (std::size_t i = 0; i < path.size(); ++i)
            {
                if (!g.isValidVertex(path[i]))
                    return false;
            }

            for (std::size_t i = 0; i + 1 < path.size(); ++i)
            {
                int u = path[i];
                int v = path[i + 1];

                Cost minWeight = INF;

                for (const auto& edge : g.neighbors(u))
                {
                    if (edge.to == v)
                        minWeight = std::min(
                            minWeight,
                            static_cast<Cost>(edge.weight));
                }

                if (minWeight == INF)
                    return false;

                pathCost += minWeight;
            }

            return pathCost == result.totalCost;
        }

        void printFailure(
            int testNumber,
            const graph::Graph& g,
            int start,
            const std::vector<int>& targets,
            Cost expected,
            const dijkstra::Result& actual,
            const char* reason)
        {
            std::cout << "\n[FAIL] Random test #" << testNumber
                << " - " << reason << '\n';

            std::cout << "Vertices: " << g.numVertices() << '\n';
            std::cout << "Start: " << start << '\n';

            std::cout << "Targets: ";
            for (int target : targets)
                std::cout << target << ' ';
            std::cout << '\n';

            std::cout << "Expected: ";
            if (expected == INF)
                std::cout << "UNREACHABLE\n";
            else
                std::cout << expected << '\n';

            std::cout << "Dijkstra: ";
            if (!actual.reachable)
                std::cout << "UNREACHABLE\n";
            else
                std::cout << actual.totalCost << '\n';

            std::cout << "Edges:\n";
            for (int u = 0; u < g.numVertices(); ++u)
            {
                for (const auto& edge : g.neighbors(u))
                {
                    std::cout << "  " << u << " -> "
                        << edge.to << " (weight "
                        << edge.weight << ")\n";
                }
            }

            std::cout << "Dijkstra path: ";
            for (int vertex : actual.path)
                std::cout << vertex << ' ';
            std::cout << '\n';
        }

    } // namespace

    int runDifferentialTests()
    {
        std::cout << "\n===== DIFFERENTIAL TESTS =====\n";

        // Seed co dinh de co the lap lai cung bo test.
        std::mt19937 rng(20261124);

        std::uniform_int_distribution<int> vertexDist(5, 30);
        std::uniform_int_distribution<int> weightDist(0, 20);
        std::uniform_int_distribution<int> percentDist(1, 100);

        int failed = 0;

        for (int test = 1; test <= NUMBER_OF_TESTS; ++test)
        {
            int n = vertexDist(rng);
            graph::Graph g(n);

            // Tao do thi co huong voi xac suat canh khoang 18%.
            for (int u = 0; u < n; ++u)
            {
                for (int v = 0; v < n; ++v)
                {
                    if (percentDist(rng) <= 18)
                        g.addEdge(u, v, weightDist(rng));
                }
            }

            // Them mot so canh song song de kiem tra truong hop dac biet.
            for (int i = 0; i < n / 2; ++i)
            {
                if (percentDist(rng) <= 30)
                {
                    int u = std::uniform_int_distribution<int>(0, n - 1)(rng);
                    int v = std::uniform_int_distribution<int>(0, n - 1)(rng);
                    g.addEdge(u, v, weightDist(rng));
                }
            }

            int start = std::uniform_int_distribution<int>(0, n - 1)(rng);

            // Chon tu 1 den 4 target khong trung nhau.
            std::vector<int> vertices(n);
            for (int i = 0; i < n; ++i)
                vertices[i] = i;

            std::shuffle(vertices.begin(), vertices.end(), rng);

            int targetCount =
                std::uniform_int_distribution<int>(1, 4)(rng);

            std::vector<int> targets(
                vertices.begin(),
                vertices.begin() + targetCount);

            // Tinh ket qua tham chieu bang Bellman-Ford.
            std::vector<Cost> distances = bellmanFord(g, start);
            Cost expected = expectedCost(distances, targets);

            // Chay Dijkstra.
            dijkstra::Result actual = dijkstra::findShortestPath(
                g,
                start,
                targets,
                dijkstra::StopMode::StopAtFirstTarget);

            bool expectedReachable = (expected != INF);

            if (actual.reachable != expectedReachable)
            {
                ++failed;
                printFailure(test, g, start, targets,
                    expected, actual, "Reachability mismatch");
                break;
            }

            if (expectedReachable && actual.totalCost != expected)
            {
                ++failed;
                printFailure(test, g, start, targets,
                    expected, actual, "Total cost mismatch");
                break;
            }

            if (actual.reachable &&
                !validatePath(g, actual, start, targets))
            {
                ++failed;
                printFailure(test, g, start, targets,
                    expected, actual, "Invalid returned path");
                break;
            }
        }

        if (failed == 0)
        {
            std::cout << "[PASS] " << NUMBER_OF_TESTS
                << " random graphs checked against Bellman-Ford\n";
        }

        std::cout << "Differential tests failed: " << failed << '\n';

        return failed;
    }

} // namespace testing
