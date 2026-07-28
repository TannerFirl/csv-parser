// Standalone benchmark harness for the RawCSVFieldList/CSVFieldScalarList
// block-handle vector pre-reservation optimization.
//
// Exercises DataFrame::insert_row repeatedly, which is the code path called
// out in the optimization commit as dominated by RawCSVData construction
// (one construction per inserted row via make_inserted_csv_row), and thus by
// the constructor-time block-handle vector sizing that the commit changes.
//
// This file is identical in the "before" and "after" trees; only the
// library headers under include/ differ between the two measurements.

#include <chrono>
#include <cstdio>
#include <sstream>
#include <string>

#include "csv.hpp"

int main() {
    using namespace csv;

    const int kNumRows = 5000;

    std::istringstream input("id,name,value\n0,Seed,0\n");
    CSVReader reader(input);
    DataFrame<> frame(reader, "id", DataFrameOptions::DuplicateKeyPolicy::KEEP_FIRST);

    auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < kNumRows; ++i) {
        std::string id = std::to_string(i + 1);
        std::string name = "Row" + id;
        std::string value = std::to_string((i * 7) % 1000);
        frame.insert_row(frame.size(), { id, name, value });
    }

    auto end = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    // Prevent the optimizer from discarding the work, and provide a trivial
    // sanity check that rows were actually inserted.
    if (frame.size() != static_cast<size_t>(kNumRows + 1)) {
        std::fprintf(stderr, "unexpected frame size: %zu\n", frame.size());
        return 1;
    }

    std::printf("PERF_TIME_SEC=%.6f\n", elapsed);
    return 0;
}
