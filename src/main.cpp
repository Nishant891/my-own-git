#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <bits/stdc++.h>
#include <vector>
#include <zlib.h>
#include <openssl/sha.h>

using namespace std;

string decompressFile(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    // Read compressed data
    vector<char> compressedData((istreambuf_iterator<char>(file)),
                                istreambuf_iterator<char>());
    file.close();
    
    // Decompress
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    stream.avail_in = compressedData.size();
    stream.next_in = reinterpret_cast<Bytef*>(compressedData.data());
    
    if (inflateInit(&stream) != Z_OK) {
        return "";
    }
    
    string result;
    char buffer[1024];
    
    do {
        stream.avail_out = sizeof(buffer);
        stream.next_out = reinterpret_cast<Bytef*>(buffer);
        
        int ret = inflate(&stream, Z_NO_FLUSH);
        if (ret == Z_STREAM_ERROR) {
            inflateEnd(&stream);
            return "";
        }
        
        result.append(buffer, sizeof(buffer) - stream.avail_out);
    } while (stream.avail_out == 0);
    
    inflateEnd(&stream);
    return result;
}

int main(int argc, char *argv[])
{
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // You can use print statements as follows for debugging, they'll be visible when running tests.
    std::cerr << "Logs from your program will appear here!\n";

    // Uncomment this block to pass the first stage
    //
    if (argc < 2) {
        std::cerr << "No command provided.\n";
        return EXIT_FAILURE;
    }
    //
    std::string command = argv[1];
    
    if (command == "init") {
        try {
            std::filesystem::create_directory(".git");
            std::filesystem::create_directory(".git/objects");
            std::filesystem::create_directory(".git/refs");
    
            std::ofstream headFile(".git/HEAD");
            if (headFile.is_open()) {
                headFile << "ref: refs/heads/main\n";
                headFile.close();
            } else {
                std::cerr << "Failed to create .git/HEAD file.\n";
                return EXIT_FAILURE;
            }
    
            std::cout << "Initialized git directory\n";
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << e.what() << '\n';
            return EXIT_FAILURE;
        }
    } else if (command == "cat-file") {
        if(argc <= 3){
            cout<<"There must be atleast 4 arguments\n";
            return EXIT_FAILURE;
        }

        string flag = argv[2];

        if(flag != "-p"){
            cout<<"The flag should be -p\n";
            return EXIT_FAILURE;
        }

        string value = argv[3];
        string dir = value.substr(0,2);      // ✅ Correct - first 2 chars
        string blob_sha = value.substr(2);   // ✅ Correct - remaining chars

        string path = ".git/objects/" + dir + "/" + blob_sha;
        string decompressed = decompressFile(path);
        if (decompressed.empty()) {
            cout << "Could not read or decompress file\n";
            return EXIT_FAILURE;
        }
        
        const auto nullPos = decompressed.find('\0');
        if (nullPos != string::npos) {
            const auto object_content = decompressed.substr(nullPos + 1);
            cout << object_content << flush;
        } else {
            cout << "The object format is not valid\n";
            return EXIT_FAILURE;
        }
 
    } else if (command == "hash-object") {
        if(argc <= 3){
            cout<<"There must be atleast 4 arguments\n";
            return EXIT_FAILURE;
        }

        string flag = argv[2];

        if(flag != "-w"){
            cout<<"The flag should be -w\n";
            return EXIT_FAILURE;
        }

        string filename = argv[3];

        ifstream file(filename, ios::binary);

        if(!file.is_open()){
            cout << "Could not open file: " << filename << "\n";
            return EXIT_FAILURE;
        }
        
        //Now we read the contents of the file annd then create the blob object
        string content = {istreambuf_iterator<char>(file), istreambuf_iterator<char>()};
        file.close();

        string obj_data = "blob " + to_string(content.size()) + "\0" + content;

        unsigned char hash[SHA_DIGEST_LENGTH];
        SHA1(reinterpret_cast<const unsigned char*>(obj_data.c_str()), 
             obj_data.size(), hash);

        string sha_hex;

        for(int i = 0; i < SHA_DIGEST_LENGTH; i++){
            char hex[3];
            sprintf(hex, "%02x", hash[i]);
            sha_hex += hex;
        }

        string dir = sha_hex.substr(0,2);
        string file_part = sha_hex.substr(2);
        string dir_path = ".git/objects/" + dir;
        string file_path = dir_path + "/" + file_part;

        filesystem::create_directory(dir_path);

        ofstream output(file_path, ios::binary);
        if (!output.is_open()) {
            cout << "Could not create object file\n";
            return EXIT_FAILURE;
        }
        
        z_stream stream;
        stream.zalloc = Z_NULL;
        stream.zfree = Z_NULL;
        stream.opaque = Z_NULL;
        
        if (deflateInit(&stream, Z_DEFAULT_COMPRESSION) != Z_OK) {
            cout << "Failed to initialize compression\n";
            return EXIT_FAILURE;
        }

        stream.avail_in = obj_data.size();
        stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(obj_data.c_str()));
        
        char buffer[1024];
        do {
            stream.avail_out = sizeof(buffer);
            stream.next_out = reinterpret_cast<Bytef*>(buffer);
            
            int ret = deflate(&stream, Z_FINISH);
            if (ret == Z_STREAM_ERROR) {
                deflateEnd(&stream);
                cout << "Compression failed\n";
                return EXIT_FAILURE;
            }
            
            output.write(buffer, sizeof(buffer) - stream.avail_out);
        } while (stream.avail_out == 0);
        
        deflateEnd(&stream);
        output.close();
        
        // Output the SHA-1 hash
        cout << sha_hex << "\n";
 
    } else {
        std::cerr << "Unknown command " << command << '\n';
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}
