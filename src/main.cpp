// ============================================================
// Compiler Construction - Assignment 3
// Bottom-Up Parser: SLR(1) and LR(1) Implementation
// ============================================================

#include "grammar.h"
#include "items.h"
#include "parsing_table.h"
#include "slr_parser.h"
#include "lr1_parser.h"
#include "stack.h"
#include "tree.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

// ============================================================
// Utility: Tokenize an input string into symbols
// ============================================================
std::vector<std::string> tokenizeInput(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;
    while (iss >> token) {
        if (token != "$") { // Remove $ if user included it
            tokens.push_back(token);
        }
    }
    return tokens;
}

// ============================================================
// Utility: Read input strings from file
// ============================================================
std::vector<std::vector<std::string>> readInputFile(const std::string& filename) {
    std::vector<std::vector<std::string>> inputs;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open input file: " << filename << std::endl;
        return inputs;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Trim the line
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue; // Skip empty lines
        if (line[start] == '#') continue; // Skip comments

        std::vector<std::string> tokens = tokenizeInput(line);
        if (!tokens.empty()) {
            inputs.push_back(tokens);
        }
    }
    file.close();
    return inputs;
}

// ============================================================
// Process a single grammar: build SLR and LR1, parse inputs
// ============================================================
void processGrammar(const std::string& grammarFile,
                    const std::vector<std::vector<std::string>>& inputs,
                    std::ostream& out)
{
    using Clock = std::chrono::high_resolution_clock;

    out << std::string(80, '=') << std::endl;
    out << "Processing Grammar: " << grammarFile << std::endl;
    out << std::string(80, '=') << std::endl << std::endl;

    // ---- Step 1: Load and augment grammar ----
    Grammar grammar;
    if (!grammar.loadFromFile(grammarFile)) {
        out << "Failed to load grammar from file." << std::endl;
        return;
    }

    out << "=== Original Grammar ===" << std::endl;
    grammar.display(out);

    grammar.augment();

    out << "=== Augmented Grammar ===" << std::endl;
    grammar.display(out);

    // ---- Step 2: Compute FIRST and FOLLOW sets ----
    grammar.computeFirstSets();
    grammar.computeFollowSets();
    grammar.displayFirstFollow(out);

    // ---- Step 3: Build LR(0) canonical collection and SLR(1) table ----
    out << std::string(60, '-') << std::endl;
    out << "Building SLR(1) Parser..." << std::endl;
    out << std::string(60, '-') << std::endl << std::endl;

    std::map<std::pair<int, std::string>, int> lr0GotoMap;
    auto slrStartTime = Clock::now();
    std::vector<LR0ItemSet> lr0Collection = ItemSetBuilder::buildLR0Collection(grammar, lr0GotoMap);
    auto slrItemsTime = Clock::now();

    ItemSetBuilder::displayLR0Collection(lr0Collection, grammar, out);

    ParsingTable slrTable;
    slrTable.buildSLR(grammar, lr0Collection, lr0GotoMap);
    auto slrTableTime = Clock::now();

    slrTable.display(grammar, out);
    slrTable.displayConflicts(out);

    // ---- Step 4: Build LR(1) canonical collection and LR(1) table ----
    out << std::string(60, '-') << std::endl;
    out << "Building LR(1) Parser..." << std::endl;
    out << std::string(60, '-') << std::endl << std::endl;

    std::map<std::pair<int, std::string>, int> lr1GotoMap;
    auto lr1StartTime = Clock::now();
    std::vector<LR1ItemSet> lr1Collection = ItemSetBuilder::buildLR1Collection(grammar, lr1GotoMap);
    auto lr1ItemsTime = Clock::now();

    ItemSetBuilder::displayLR1Collection(lr1Collection, grammar, out);

    ParsingTable lr1Table;
    lr1Table.buildLR1(grammar, lr1Collection, lr1GotoMap);
    auto lr1TableTime = Clock::now();

    lr1Table.display(grammar, out);
    lr1Table.displayConflicts(out);

    // ---- Step 5: Parse input strings with both parsers ----
    if (!inputs.empty()) {
        SLRParser slrParser;
        LR1Parser lr1Parser;

        for (size_t idx = 0; idx < inputs.size(); idx++) {
            const auto& input = inputs[idx];

            // Build input string for display
            std::string inputStr;
            for (size_t i = 0; i < input.size(); i++) {
                if (i > 0) inputStr += " ";
                inputStr += input[i];
            }

            out << std::string(60, '-') << std::endl;
            out << "Parsing Input " << (idx + 1) << ": " << inputStr << std::endl;
            out << std::string(60, '-') << std::endl;

            // SLR(1) Parsing
            out << std::endl << "--- SLR(1) Parsing ---" << std::endl;
            auto slrParseStart = Clock::now();
            bool slrAccepted = slrParser.parse(input, grammar, slrTable, out);
            auto slrParseEnd = Clock::now();

            if (slrAccepted) {
                TreeNode* slrTree = slrParser.getParseTree();
                if (slrTree) {
                    ParseTree tree;
                    tree.root = slrTree;
                    tree.display(out);
                    tree.root = nullptr; // Prevent double-delete
                    delete slrTree;
                }
            }

            // LR(1) Parsing
            out << std::endl << "--- LR(1) Parsing ---" << std::endl;
            auto lr1ParseStart = Clock::now();
            bool lr1Accepted = lr1Parser.parse(input, grammar, lr1Table, out);
            auto lr1ParseEnd = Clock::now();

            if (lr1Accepted) {
                TreeNode* lr1Tree = lr1Parser.getParseTree();
                if (lr1Tree) {
                    ParseTree tree;
                    tree.root = lr1Tree;
                    tree.display(out);
                    tree.root = nullptr;
                    delete lr1Tree;
                }
            }

            // Parse time comparison
            auto slrParseDuration = std::chrono::duration_cast<std::chrono::microseconds>(slrParseEnd - slrParseStart).count();
            auto lr1ParseDuration = std::chrono::duration_cast<std::chrono::microseconds>(lr1ParseEnd - lr1ParseStart).count();

            out << "Parse time - SLR(1): " << slrParseDuration << " us, LR(1): " << lr1ParseDuration << " us" << std::endl;
            out << std::endl;
        }
    }

    // ---- Step 6: Performance Comparison ----
    auto slrItemsDuration = std::chrono::duration_cast<std::chrono::microseconds>(slrItemsTime - slrStartTime).count();
    auto slrTableDuration = std::chrono::duration_cast<std::chrono::microseconds>(slrTableTime - slrItemsTime).count();
    auto lr1ItemsDuration = std::chrono::duration_cast<std::chrono::microseconds>(lr1ItemsTime - lr1StartTime).count();
    auto lr1TableDuration = std::chrono::duration_cast<std::chrono::microseconds>(lr1TableTime - lr1ItemsTime).count();

    out << std::string(60, '=') << std::endl;
    out << "COMPARISON: SLR(1) vs LR(1)" << std::endl;
    out << std::string(60, '=') << std::endl;

    out << std::left << std::setw(35) << "Metric"
        << std::setw(15) << "SLR(1)"
        << std::setw(15) << "LR(1)" << std::endl;
    out << std::string(65, '-') << std::endl;

    out << std::setw(35) << "Number of States"
        << std::setw(15) << lr0Collection.size()
        << std::setw(15) << lr1Collection.size() << std::endl;

    out << std::setw(35) << "ACTION table entries"
        << std::setw(15) << slrTable.actionTable.size()
        << std::setw(15) << lr1Table.actionTable.size() << std::endl;

    out << std::setw(35) << "GOTO table entries"
        << std::setw(15) << slrTable.gotoTable.size()
        << std::setw(15) << lr1Table.gotoTable.size() << std::endl;

    out << std::setw(35) << "Conflicts detected"
        << std::setw(15) << slrTable.conflicts.size()
        << std::setw(15) << lr1Table.conflicts.size() << std::endl;

    out << std::setw(35) << "Items construction time (us)"
        << std::setw(15) << slrItemsDuration
        << std::setw(15) << lr1ItemsDuration << std::endl;

    out << std::setw(35) << "Table construction time (us)"
        << std::setw(15) << slrTableDuration
        << std::setw(15) << lr1TableDuration << std::endl;

    out << std::setw(35) << "Grammar is valid?"
        << std::setw(15) << (slrTable.isValid ? "Yes" : "No")
        << std::setw(15) << (lr1Table.isValid ? "Yes" : "No") << std::endl;

    out << std::endl;
}

// ============================================================
// Main Entry Point
// ============================================================
int main(int argc, char* argv[]) {
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "  Bottom-Up Parser: SLR(1) and LR(1) Implementation" << std::endl;
    std::cout << "  Compiler Construction - Assignment 3" << std::endl;
    std::cout << std::string(60, '=') << std::endl << std::endl;

    // Create output directory if it doesn't exist
    fs::create_directories("output");

    // Command line mode: parser <grammar_file> [input_file]
    if (argc >= 2) {
        std::string grammarFile = argv[1];
        std::vector<std::vector<std::string>> inputs;

        if (argc >= 3) {
            std::string inputFile = argv[2];
            inputs = readInputFile(inputFile);
        }

        // Output to both console and file
        std::ofstream outFile("output/full_output.txt");
        if (outFile.is_open()) {
            // Process to file
            processGrammar(grammarFile, inputs, outFile);
            outFile.close();
        }
        // Process to console
        processGrammar(grammarFile, inputs, std::cout);
        return 0;
    }

    // Interactive menu mode
    while (true) {
        std::cout << "\n=== Menu ===" << std::endl;
        std::cout << "1. Process a grammar file" << std::endl;
        std::cout << "2. Run all test grammars" << std::endl;
        std::cout << "3. Exit" << std::endl;
        std::cout << "Choice: ";

        int choice;
        std::cin >> choice;
        std::cin.ignore();

        if (choice == 1) {
            std::cout << "Enter grammar file path: ";
            std::string grammarFile;
            std::getline(std::cin, grammarFile);

            std::cout << "Enter input file path (or press Enter for manual input): ";
            std::string inputFile;
            std::getline(std::cin, inputFile);

            std::vector<std::vector<std::string>> inputs;
            if (!inputFile.empty()) {
                inputs = readInputFile(inputFile);
            } else {
                std::cout << "Enter input strings (one per line, empty line to finish):" << std::endl;
                std::string line;
                while (std::getline(std::cin, line) && !line.empty()) {
                    std::vector<std::string> tokens = tokenizeInput(line);
                    if (!tokens.empty()) {
                        inputs.push_back(tokens);
                    }
                }
            }

            std::ofstream outFile("output/full_output.txt");
            processGrammar(grammarFile, inputs, outFile);
            outFile.close();

            processGrammar(grammarFile, inputs, std::cout);
        }
        else if (choice == 2) {
            // Run all test grammars
            std::vector<std::string> grammarFiles = {
                "input/grammar1.txt",
                "input/grammar2.txt",
                "input/grammar3.txt",
                "input/grammar_with_conflict.txt"
            };

            // Read input files
            std::vector<std::vector<std::string>> validInputs = readInputFile("input/input_valid.txt");
            std::vector<std::vector<std::string>> invalidInputs = readInputFile("input/input_invalid.txt");

            // Combine inputs
            std::vector<std::vector<std::string>> allInputs;
            allInputs.insert(allInputs.end(), validInputs.begin(), validInputs.end());
            allInputs.insert(allInputs.end(), invalidInputs.begin(), invalidInputs.end());

            // Open output files
            std::ofstream augFile("output/augmented_grammar.txt");
            std::ofstream slrItemsFile("output/slr_items.txt");
            std::ofstream slrTableFile("output/slr_parsing_table.txt");
            std::ofstream slrTraceFile("output/slr_trace.txt");
            std::ofstream lr1ItemsFile("output/lr1_items.txt");
            std::ofstream lr1TableFile("output/lr1_parsing_table.txt");
            std::ofstream lr1TraceFile("output/lr1_trace.txt");
            std::ofstream compFile("output/comparison.txt");
            std::ofstream treeFile("output/parse_trees.txt");

            for (const auto& gf : grammarFiles) {
                if (!fs::exists(gf)) {
                    std::cout << "Skipping " << gf << " (file not found)" << std::endl;
                    continue;
                }

                std::cout << std::string(60, '=') << std::endl;
                std::cout << "Processing: " << gf << std::endl;
                std::cout << std::string(60, '=') << std::endl;

                Grammar grammar;
                if (!grammar.loadFromFile(gf)) continue;

                grammar.augment();
                grammar.computeFirstSets();
                grammar.computeFollowSets();

                // Write augmented grammar
                augFile << "File: " << gf << std::endl;
                grammar.display(augFile);
                grammar.displayFirstFollow(augFile);
                augFile << std::endl;

                // Build LR(0) and SLR table
                std::map<std::pair<int, std::string>, int> lr0GotoMap;
                auto lr0Collection = ItemSetBuilder::buildLR0Collection(grammar, lr0GotoMap);

                slrItemsFile << "File: " << gf << std::endl;
                ItemSetBuilder::displayLR0Collection(lr0Collection, grammar, slrItemsFile);
                slrItemsFile << std::endl;

                ParsingTable slrTable;
                slrTable.buildSLR(grammar, lr0Collection, lr0GotoMap);

                slrTableFile << "File: " << gf << std::endl;
                slrTable.display(grammar, slrTableFile);
                slrTable.displayConflicts(slrTableFile);
                slrTableFile << std::endl;

                // Build LR(1) and LR(1) table
                std::map<std::pair<int, std::string>, int> lr1GotoMap;
                auto lr1Collection = ItemSetBuilder::buildLR1Collection(grammar, lr1GotoMap);

                lr1ItemsFile << "File: " << gf << std::endl;
                ItemSetBuilder::displayLR1Collection(lr1Collection, grammar, lr1ItemsFile);
                lr1ItemsFile << std::endl;

                ParsingTable lr1Table;
                lr1Table.buildLR1(grammar, lr1Collection, lr1GotoMap);

                lr1TableFile << "File: " << gf << std::endl;
                lr1Table.display(grammar, lr1TableFile);
                lr1Table.displayConflicts(lr1TableFile);
                lr1TableFile << std::endl;

                // Comparison
                compFile << "File: " << gf << std::endl;
                compFile << "SLR(1) States: " << lr0Collection.size()
                         << "  LR(1) States: " << lr1Collection.size() << std::endl;
                compFile << "SLR(1) Conflicts: " << slrTable.conflicts.size()
                         << "  LR(1) Conflicts: " << lr1Table.conflicts.size() << std::endl;
                compFile << "SLR(1) Valid: " << (slrTable.isValid ? "Yes" : "No")
                         << "  LR(1) Valid: " << (lr1Table.isValid ? "Yes" : "No") << std::endl;
                compFile << std::endl;

                // Determine which inputs to use based on grammar
                std::vector<std::vector<std::string>> grammarInputs;

                // For grammar3 (L = R), use specific inputs
                if (gf.find("grammar3") != std::string::npos) {
                    grammarInputs.push_back({"id"});
                    grammarInputs.push_back({"*", "id"});
                    grammarInputs.push_back({"id", "=", "id"});
                    grammarInputs.push_back({"*", "id", "=", "id"});
                    grammarInputs.push_back({"id", "=", "*", "id"});
                } else if (gf.find("grammar_with_conflict") != std::string::npos) {
                    grammarInputs.push_back({"other"});
                    grammarInputs.push_back({"if", "id", "then", "other"});
                    grammarInputs.push_back({"if", "id", "then", "other", "else", "other"});
                    grammarInputs.push_back({"if", "id", "then", "if", "id", "then", "other", "else", "other"});
                } else {
                    // Expression grammar inputs
                    grammarInputs.push_back({"id"});
                    grammarInputs.push_back({"id", "+", "id"});
                    grammarInputs.push_back({"id", "+", "id", "*", "id"});
                    grammarInputs.push_back({"(", "id", "+", "id", ")", "*", "id"});
                    grammarInputs.push_back({"id", "*", "id", "+", "id"});
                    // Invalid inputs
                    grammarInputs.push_back({"id", "+", "+", "id"});
                    grammarInputs.push_back({"id", "+"});
                    grammarInputs.push_back({"(", "id"});
                }

                // Parse with both parsers
                SLRParser slrParser;
                LR1Parser lr1Parser;

                for (size_t idx = 0; idx < grammarInputs.size(); idx++) {
                    const auto& inp = grammarInputs[idx];
                    std::string inputStr;
                    for (size_t i = 0; i < inp.size(); i++) {
                        if (i > 0) inputStr += " ";
                        inputStr += inp[i];
                    }

                    slrTraceFile << "Grammar: " << gf << "  Input: " << inputStr << std::endl;
                    lr1TraceFile << "Grammar: " << gf << "  Input: " << inputStr << std::endl;

                    std::cout << "\n  Input: " << inputStr << std::endl;

                    // SLR Parse
                    if (slrTable.isValid) {
                        bool slrOk = slrParser.parse(inp, grammar, slrTable, slrTraceFile);
                        std::cout << "    SLR(1): " << (slrOk ? "ACCEPTED" : "REJECTED") << std::endl;

                        if (slrOk) {
                            TreeNode* tree = slrParser.getParseTree();
                            if (tree) {
                                treeFile << "Grammar: " << gf << "  Input: " << inputStr << "  Parser: SLR(1)" << std::endl;
                                ParseTree pt;
                                pt.root = tree;
                                pt.display(treeFile);
                                pt.root = nullptr;
                                delete tree;
                            }
                        }
                    } else {
                        slrTraceFile << "  (Skipped - grammar has SLR(1) conflicts)" << std::endl;
                        std::cout << "    SLR(1): SKIPPED (conflicts)" << std::endl;
                    }

                    // LR(1) Parse
                    if (lr1Table.isValid) {
                        bool lr1Ok = lr1Parser.parse(inp, grammar, lr1Table, lr1TraceFile);
                        std::cout << "    LR(1):  " << (lr1Ok ? "ACCEPTED" : "REJECTED") << std::endl;

                        if (lr1Ok) {
                            TreeNode* tree = lr1Parser.getParseTree();
                            if (tree) {
                                treeFile << "Grammar: " << gf << "  Input: " << inputStr << "  Parser: LR(1)" << std::endl;
                                ParseTree pt;
                                pt.root = tree;
                                pt.display(treeFile);
                                pt.root = nullptr;
                                delete tree;
                            }
                        }
                    } else {
                        lr1TraceFile << "  (LR(1) table has conflicts)" << std::endl;
                        std::cout << "    LR(1):  SKIPPED (conflicts)" << std::endl;
                    }

                    slrTraceFile << std::endl;
                    lr1TraceFile << std::endl;
                }

                // Display on console
                grammar.display(std::cout);
                slrTable.displayConflicts(std::cout);
                lr1Table.displayConflicts(std::cout);
            }

            augFile.close();
            slrItemsFile.close();
            slrTableFile.close();
            slrTraceFile.close();
            lr1ItemsFile.close();
            lr1TableFile.close();
            lr1TraceFile.close();
            compFile.close();
            treeFile.close();

            std::cout << std::endl << "All output files written to output/ directory." << std::endl;
        }
        else if (choice == 3) {
            break;
        }
        else {
            std::cout << "Invalid choice." << std::endl;
        }
    }

    return 0;
}
