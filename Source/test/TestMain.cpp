
#include "Benchmark.h"
#include "TestRunner.h"
#include "DifferentialTest.h"

#include <iostream>

int main()
{
    std::cout << "Starting Dijkstra tests...\n";

    const int fixedFailed =
        testing::runDijkstraTests();

    const int differentialFailed =
        testing::runDifferentialTests();

    // Chay benchmark va nhan ket qua.
    const int benchmarkFailed =
        testing::runDijkstraBenchmark();

    const int totalFailed =
        fixedFailed + differentialFailed + benchmarkFailed;

    if (totalFailed == 0)
    {
        std::cout << "\nAll tests passed!\n";
        return 0;
    }

    std::cout << "\nSome tests failed!\n";
    std::cout << "Fixed tests failed: "
        << fixedFailed << '\n';
    std::cout << "Differential tests failed: "
        << differentialFailed << '\n';
    std::cout << "Benchmark issues: "
        << benchmarkFailed << '\n';
    std::cout << "Total failed: "
        << totalFailed << '\n';

    return 1;
}
