#include "Benchmark.h"
#include "TestRunner.h"
#include "DifferentialTest.h"

#include <iostream>

int main()
{
    std::cout << "Starting Dijkstra tests...\n";

    const int fixedFailed = testing::runDijkstraTests();

    const int differentialFailed = testing::runDifferentialTests();

    const int totalFailed = fixedFailed + differentialFailed;

    // Chay benchmark sau khi kiem thu.
    testing::runDijkstraBenchmark();

    if (totalFailed == 0)
    {
        std::cout << "\nAll tests passed!\n";
        return 0;
    }

    std::cout << "\nSome tests failed!\n";
    std::cout << "Total failed: " << totalFailed << '\n';

    return 1;
}
