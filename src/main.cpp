#include <iostream>
#include <string>
#include <sstream>
#include <vector>

const std::string integre_cmds[] = {
  "echo","exit","type"
};

bool isIntegreCmd(const std::string& cmd)
{
  for(std::string integre_cmd : integre_cmds)
  {
    if(integre_cmd == cmd)
       return true;
  }
  return false;
}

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

    size_t pos,begin = 0;
    std::vector<std::string> words;

    pos = input.find(' ',begin);
    words.push_back(input.substr(begin,pos - begin));
    words.push_back(input.substr(pos + 1, input.size() - begin)); //pos + 1 , ignore l'espace
    
    if(!words.empty())
    {
      if(words[0] == "echo")
      {
        std::cout << words[1] << std::endl;
      }
      else if(words[0] == "type")
      {
         if(isIntegreCmd(words[1]))
         {
            std::cout << words[1] << " is a shell builtin" << std::endl;
         }
         else
         {
            std::cout << words[1] << ": not found" << std::endl;
         }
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
