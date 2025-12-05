#include <string>
#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <queue>

using U8 = u_int8_t;
using U16 = u_int16_t;
using U32 = u_int32_t;
using U64 = u_int64_t;

using S8 = int8_t;
using S16 = int16_t;
using S32 = int32_t;
using S64 = int64_t;

/*
TODO:
- Calculate the best word to guess given a set of datapoints (results of other people's guesses and their history)
- Compute the top k most likely words a person is using to guess (weighting ties perhaps by how 'good' the guess word is)
*/


static constexpr U8 kWordSize = 5;

enum class GuessCharResult : U8
{
    GREEN,
    YELLOW,
    GRAY
};

static GuessCharResult convert (char c)
{
    switch (c)
    {
        case 'G': return GuessCharResult::GREEN;
        case 'Y': return GuessCharResult::YELLOW;
        case 'B': return GuessCharResult::GRAY;
        default:
            std::cerr << "ERR: Cannot convert '" << c << "' to GuessCharResult." << std::endl;
            exit (EXIT_FAILURE);
    }
}

struct Guess
{
    GuessCharResult result[kWordSize];
    char target[kWordSize];

    bool operator==(const Guess &o)
    {
        bool equal = true;
        for (int i = 0; i < kWordSize; i++)
        {
            equal &= result[i] == o.result[i];
            equal &= target[i] == o.target[i];
        }
        return equal;
    }

    std::string to_string ()
    {
        std::string str;
        for (int i = 0; i < kWordSize; i++)
        {
            str += target[i];
        }
        str += " (";
        for (int i = 0; i < kWordSize; i++)
        {
            switch (result[i])
            {
                case GuessCharResult::GREEN:
                    str += "G";
                    break;
                case GuessCharResult::YELLOW:
                    str += "Y";
                    break;
                case GuessCharResult::GRAY:
                    str += "B";
                    break;
            }
        }
        str += ")";
        return str;
    }
};

Guess calculate_result (const std::string &word, const std::string &target)
{
    if (word.size () != kWordSize || target.size () != kWordSize)
    {
        std::cerr << "ERR: invalid word or target word size." << std::endl;
        exit (EXIT_FAILURE);
    }

    Guess g;
    bool used[kWordSize] = {0};
    for (int i = 0; i < kWordSize; i++)
    {
        g.target[i] = target[i];

        if (word[i] == target[i])
        {
            g.result[i] = GuessCharResult::GREEN;
        }
        else
        {
            bool found = false;
            for (int j = 0; j < kWordSize; j++)
            {
                if (!used[j] && word[i] == target[j])
                {
                    used[j] = true;
                    found = true;
                    g.result[i] = GuessCharResult::YELLOW;
                }
            }

            if (!found)
            {
                g.result[i] = GuessCharResult::GRAY;
            }
        }
    }
    return g;
}

class Guesser
{
public:
    Guesser (std::istream &in)
    {
        read_word_list (in);
    }

    void predict (std::istream &in, std::ostream &out, Guess &guess)
    {
        U16 *counts = new U16[word_list.size ()];

        if (!counts)
        {
            std::cerr << "ERR: memory allocation failed." << std::endl;
            exit (EXIT_FAILURE);
        }

        for (size_t i = 0; i < word_list.size (); i++)
        {
            counts[i] = 0;
        }

        std::string line;
        while (getline (in, line))
        {
            while (line == "" && getline(in, line))
            {
                // Skip empty lines.
            }

            if (line == "")
            {
                break;
            }

            const std::string target_word_str = line;
            if (target_word_str.length () != kWordSize)
            {
                std::cerr << "ERR: invalid target word length in player guess data '" << target_word_str << "'" << std::endl;
                exit (EXIT_FAILURE);
            }

            std::vector<std::string> guess_results;
            while (getline (in, line) && line != "")
            {
                guess_results.push_back (line);
                std::cout << "Reading " << line << std::endl;
            }


            constexpr U8 kWhichGuess = 0;
            if (guess_results.size () <= kWhichGuess)
            {
                continue;
            }

            const std::string guess_result_str = guess_results[kWhichGuess];
            if (guess_result_str.length () != kWordSize)
            {
                std::cerr << "ERR: invalid guess length in player guess data '" << guess_result_str << "'" << std::endl;
                exit (EXIT_FAILURE);
            }

            Guess g;
            for (int i = 0; i < kWordSize; i++)
            {
                g.result[i] = convert (guess_result_str[i]);
                g.target[i] = target_word_str[i];
            }

            std::cout << "Parsed '" << guess_result_str << "' => " << g.to_string() << std::endl;

            for (size_t i = 0; i < word_list.size (); i++)
            {
                const std::string &word = word_list[i];
                if (calculate_result (word, target_word_str) == g)
                {
                    counts[i]++;
                }
            }
        }

        size_t max_word_i = 0;
        std::vector<std::string> tied_max;
        for (size_t i = 0; i < word_list.size (); i++)
        {
            if (counts[i] > counts[max_word_i])
            {
                max_word_i = i;
                tied_max.clear ();
                tied_max.push_back (word_list[i]);
            }
            else if (counts[i] == counts[max_word_i])
            {
                tied_max.push_back (word_list[i]);
            }
        }

        std::cout << "Predicted start word/s is/are with " << counts[max_word_i] << " hits:\n";
        for (std::string word : tied_max)
        {
            std::cout << word << ", ";
        }
        std::cout << std::endl;

        delete[] counts;
    }

private:
    std::vector<std::string> word_list;

    void read_word_list (std::istream &in)
    {
        std::string line;
        while (getline (in, line))
        {
            if (line.size () != kWordSize)
            {
                std::cerr << "ERR: Word '" << line <<  "' is not " << std::to_string(kWordSize) << " characters long!" << std::endl;
                exit (EXIT_FAILURE);
            }

            word_list.push_back (line);
        }

        std::cout << "Read " << word_list.size () << " words." << std::endl;
    }
};

int main(int argc, char *argv[])
{
    std::ifstream word_list_file ("wordle_valid_words.txt");
    if (!word_list_file.is_open()) {
        std::cerr << "ERR: failed to open file!" << std::endl;
        return EXIT_FAILURE;
    }

    Guesser guesser (word_list_file);
    word_list_file.close ();

    std::string line;
    std::cout << "\n>> ";
    while (getline(std::cin, line))
    {
        std::vector<std::string> args;
        size_t pos = 0;
        size_t next = 0;
        while ((next = line.find (' ', pos)) != std::string::npos)
        {
            args.push_back (line.substr(pos, next - pos));
            pos = next + 1;
        }
        args.push_back (line.substr (pos));

        if (args[0] == "q" || args[0] == "quit")
        {
            break;
        }
        else if (args[0] == "h" || args[0] == "help")
        {
            std::cout << "Commands:\n";
            std::cout << "q, quit:\n";
            std::cout << "h, help:\n";
            std::cout << "r, run <file> <result_pattern>:\n\t<file> - path to a data file containing the previous wordle answers and player's guess results in the form\n\n";
            std::cout << "<wordle answer>\n<guess 1's result pattern>\n<guess 2's result pattern>\n...\n\n";
            std::cout << "with a newline in between each day's wordle.\nThe result pattern is of the form GREEN(G), YELLOW(Y), GRAY(B).\n";
            std::cout << "So if a player's guess resulted in 2 GREENs, followed by 1 YELLOW, and 2 GRAYs, the corresponding encoding would be 'GGYBB'.\n";
            std::cout << std::endl;
        }
        else if (args[0] == "r" || args[0] == "run")
        {
            if (args.size () != 3)
            {
                std::cerr << "Expected two arguments: path to data file and today's guess." << std::endl;
            }
            else
            {
                Guess guess;
                for (size_t i = 0; i < kWordSize; i++)
                {
                    guess.result[i] = convert(args[2][i]);
                }

                std::ifstream file (args[1]);
                guesser.predict (file, std::cout, guess);
                file.close ();
            }
        }
        else
        {
            std::cerr << "Unknown command '" << line << "'. Type 'help' for command list." << std::endl;
        }

        std::cout << "\n>> ";
    }

    std::cout << "Exiting!" << std::endl;
}