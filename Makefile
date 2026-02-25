CPPFLAG = -Wall -Wextra -Werror -std=c++98 -fsanitize=address
SRC = main.cpp Server.cpp Commands.cpp utils.cpp
HDR = $(wildcard inc/*.hpp)
NAME = ircserv
CC = c++

# Define object files
OBJ = $(SRC:src/%.cpp=src/%.o)

all: $(NAME)

$(NAME): $(OBJ)
	@echo "\033[32mCompiling $(NAME)...\033[0m"
	@echo "Object files: $(OBJ)"
	$(CC) $(CPPFLAG) $(OBJ) -o $(NAME)
	@echo "\033[32mDone!\033[0m"

# Rule to build object files from source files
src/%.o: src/%.cpp $(HDR)
	@echo "Compiling $<..."
	$(CC) $(CPPFLAG) -c $< -o $@

clean:
	@echo "Cleaning up..."
	rm -f src/*.o

fclean: clean
	@rm -rf $(NAME)
	@echo "Fully cleaned!"

re: fclean all
