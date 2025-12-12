#include <iostream>
#include <string>
#include <sstream>
#include <vector>

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true)
  {
    // Uncomment this block to pass the first stage
    std::cout << "$ ";
    std::string input;
    std::getline(std::cin, input);
    if(input == "exit")
      break;

    std::istringstream iss(input);
    std::vector<std::string> words;
    std::string word;
    while (iss >> word)
    {
        words.push_back(word); 
    }
    if(!words.empty())
    {
      if(words[0] == "echo")
      {
        std::cout << words[1] << std::endl;
      }
      else
      {
        std::cout << input << ": command not found" << std::endl;
      }
    }
    else
      std::cout << input << ": command not found" << std::endl;
  }
  return 0;
}
