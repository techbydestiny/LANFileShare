#pragma once
#include <string>
#include "tinyfiledialogs.h"

class FilePicker {
public:
    static std::string openFileDialog() {
        const char* filters[] = {"*"};
        const char* selectedFile = tinyfd_openFileDialog(
            "Select File to Send",  // Title
            "",                     // Default path
            1,                      // Number of filter patterns
            filters,                // Filter patterns
            "All Files",            // Filter description
            0                       // Allow multiple selects (0 = false)
        );
        
        return selectedFile ? std::string(selectedFile) : "";
    }
};