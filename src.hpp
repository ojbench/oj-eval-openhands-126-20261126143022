/**
 * Conway's Game of Life - Student Implementation
 * 
 * Functions to implement:
 *   Initialize()    - Read initial map from stdin
 *   Tick()          - Simulate one step
 *   PrintGame()     - Output current map in RLE format
 *   GetLiveCell()   - Return number of live cells
 */
#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <map>
#include <algorithm>
#include <unordered_map>

inline int row = -1, col = -1;
// Sparse representation: store live cell positions as (row, col) pairs
inline std::set<std::pair<int,int>> live_cells;
// Per-row index: maps row -> sorted list of live column indices
inline std::map<int, std::vector<int>> row_live_cols;
inline int live_count = 0;

/**
 * Rebuild the per-row index from live_cells set.
 */
inline void rebuild_row_index() {
    row_live_cols.clear();
    for (auto& lc : live_cells) {
        row_live_cols[lc.first].push_back(lc.second);
    }
    // Sort and deduplicate each row's column list
    for (auto& [r, cols] : row_live_cols) {
        std::sort(cols.begin(), cols.end());
    }
}

/**
 * Parse RLE input and initialize the game state.
 * Input format:
 *   First line: col row
 *   Following lines: RLE pattern ending with '!'
 *   RLE chars: digits (count), 'o' (live), 'b' (dead), '$' (newline), '!' (end)
 */
inline void Initialize() {
    std::cin >> col >> row;
    live_cells.clear();
    live_count = 0;
    row_live_cols.clear();

    // Consume the rest of the first line (newline)
    std::string dummy;
    std::getline(std::cin, dummy);

    // RLE state persists across lines
    int r = 0, c = 0;
    
    while (std::getline(std::cin, dummy)) {
        // Strip \r for Windows-style line endings
        if (!dummy.empty() && dummy.back() == '\r') {
            dummy.pop_back();
        }
        const std::string& line = dummy;
        
        size_t i = 0;
        while (i < line.size()) {
            if (line[i] == '!') {
                rebuild_row_index();
                return;
            }

            // Parse optional number
            int num = 0;
            while (i < line.size() && line[i] >= '0' && line[i] <= '9') {
                num = num * 10 + (line[i] - '0');
                i++;
            }
            if (num == 0) num = 1;

            if (i >= line.size()) break;

            if (line[i] == 'o') {
                for (int k = 0; k < num; k++) {
                    live_cells.insert({r, c});
                    live_count++;
                    c++;
                }
                i++;
            } else if (line[i] == 'b') {
                c += num;
                i++;
            } else if (line[i] == '$') {
                r += num;
                c = 0;
                i++;
            }
        }
    }
    rebuild_row_index();
}

/**
 * Simulate one step of Conway's Game of Life.
 * Uses sparse representation for efficiency.
 */
inline void Tick() {
    // Count neighbors for all cells adjacent to live cells
    std::map<std::pair<int,int>, int> neighbor_counts;

    for (auto& lc : live_cells) {
        int r = lc.first;
        int c = lc.second;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int nr = r + dr;
                int nc = c + dc;
                // Only count neighbors within grid bounds
                if (nr >= 0 && nr < row && nc >= 0 && nc < col) {
                    auto pos = std::make_pair(nr, nc);
                    neighbor_counts[pos]++;
                }
            }
        }
    }

    std::set<std::pair<int,int>> new_live;

    // Live cells survive with 2 or 3 neighbors
    for (auto& lc : live_cells) {
        int cnt = 0;
        auto it = neighbor_counts.find(lc);
        if (it != neighbor_counts.end()) {
            cnt = it->second;
        }
        if (cnt == 2 || cnt == 3) {
            new_live.insert(lc);
        }
    }

    // Dead cells with exactly 3 neighbors become alive (only within grid)
    for (auto& nc : neighbor_counts) {
        if (nc.second == 3 && live_cells.find(nc.first) == live_cells.end()) {
            new_live.insert(nc.first);
        }
    }

    live_cells = std::move(new_live);
    live_count = live_cells.size();
    rebuild_row_index();
}

/**
 * Generate RLE compressed output of the current game state.
 * Output format:
 *   Line 1: col row
 *   Line 2: RLE pattern (no newlines within pattern, ends with !)
 * 
 * RLE rules:
 *   - 'o' = live cell, 'b' = dead cell
 *   - Number prefix for consecutive same-type cells (>1)
 *   - '$' = row separator
 *   - Consecutive empty rows can be compressed with number prefix (e.g., '10$')
 *   - Trailing dead cells at end of row are implicit (omitted)
 *   - Ends with '!'
 */
inline void PrintGame() {
    std::cout << col << " " << row << "\n";

    // Find the last row with any live cell
    int last_live_row = -1;
    if (!row_live_cols.empty()) {
        last_live_row = row_live_cols.rbegin()->first;
    }

    std::string rle;
    rle.reserve(5000);

    int empty_row_count = 0;
    
    for (int r = 0; r < row; r++) {
        // Use precomputed row index
        auto it = row_live_cols.find(r);
        
        if (it == row_live_cols.end() || it->second.empty()) {
            // Empty row
            empty_row_count++;
        } else {
            // Flush any pending empty row count
            if (empty_row_count > 0) {
                if (empty_row_count > 1) {
                    rle += std::to_string(empty_row_count);
                }
                rle += "$";
                empty_row_count = 0;
            }
            
            const std::vector<int>& cols = it->second;
            
            // Walk through columns and generate RLE runs
            // Start from column 0, encode until the last live cell
            int c = 0;
            int ci = 0; // current index into cols
            
            while (ci < (int)cols.size()) {
                // Count leading dead cells before first live cell in this run
                int lead_dead = cols[ci] - c;
                if (lead_dead > 1) {
                    rle += std::to_string(lead_dead);
                } else if (lead_dead == 1) {
                    // Single dead cell - just output 'b'
                }
                if (lead_dead > 0) {
                    rle += "b";
                }
                c = cols[ci];
                
                // Count consecutive live cells starting from cols[ci]
                int live_run = 1;
                while (ci + live_run < (int)cols.size() && 
                       cols[ci + live_run] == cols[ci] + live_run) {
                    live_run++;
                }
                
                // Output the live run
                if (live_run > 1) {
                    rle += std::to_string(live_run);
                }
                rle += "o";
                
                c = cols[ci] + live_run;
                ci += live_run;
                
                // Count dead cells until next live cell
                if (ci < (int)cols.size()) {
                    int gap = cols[ci] - c;
                    if (gap > 1) {
                        rle += std::to_string(gap);
                    }
                    rle += "b";
                    c = cols[ci];
                }
            }
            
            // Add $ separator before next row (unless it's the last live row)
            if (r < last_live_row) {
                rle += "$";
            }
        }
    }

    rle += "!";
    std::cout << rle << "\n";
}

/**
 * Return the number of live cells.
 * O(1) since we maintain the count.
 */
inline int GetLiveCell() {
    return live_count;
}
