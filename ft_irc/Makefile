#*╔═════════════════════════════════════════════════════════════════════════╗*/
#*║                                                                         ║*/
#*║         ██╗    ███████╗████████╗       ██╗██████╗  ██████╗              ║*/
#*║        ██╔╝    ██╔════╝╚══██╔══╝       ██║██╔══██╗██╔════╝              ║*/
#*║       ██╔╝     █████╗     ██║          ██║██████╔╝██║                   ║*/
#*║      ██╔╝      ██╔══╝     ██║          ██║██╔══██╗██║                   ║*/
#*║     ██╔╝       ██║        ██║    ██╗   ██║██║  ██║╚██████╗              ║*/
#*║     ╚═╝        ╚═╝        ╚═╝    ╚═╝   ╚═╝╚═╝  ╚═╝ ╚═════╝              ║*/
#*║                                                                         ║*/
#*║                        42 Network Project                               ║*/
#*║                                                                         ║*/
#*║   Authors: chanin, hgamiz-g, jmondon                                    ║*/
#*║                                                                         ║*/
#*╚═════════════════════════════════════════════════════════════════════════╝*/

# ========================= COMPILATION VARIABLES ========================== #

NAME		= ircserv
CXX			= c++
CXXFLAGS	= -Wall -Werror -Wextra -std=c++98 -g
SRCDIR		= SRCS
INCDIR		= includes
OBJDIR		= .objects

# ================================ FILES ===================================== #

SRCS		= SRCS/main.cpp SRCS/styling.cpp SRCS/parameter_validations.cpp\
				SRCS/Server.cpp SRCS/Client.cpp SRCS/Parser.cpp\
				SRCS/CommandExecutor.cpp SRCS/Signal.cpp SRCS/Channel.cpp\
				SRCS/Bot.cpp
OBJS		= $(OBJDIR)/main.o $(OBJDIR)/styling.o $(OBJDIR)/parameter_validations.o\
				$(OBJDIR)/Server.o $(OBJDIR)/Client.o $(OBJDIR)/Parser.o\
				$(OBJDIR)/CommandExecutor.o $(OBJDIR)/Signal.o $(OBJDIR)/Channel.o\
				$(OBJDIR)/Bot.o
# ============================== COLORS ====================================== #

RED			= \033[0;31m
GREEN		= \033[0;32m
YELLOW		= \033[0;33m
BLUE		= \033[0;34m
MAGENTA		= \033[0;35m
CYAN		= \033[0;36m
WHITE		= \033[1;37m
RESET		= \033[0m

# ================================ ICONS ====================================== #

CHECK		= ✓
CROSS		= ✗
GEAR		= ⚙
ROCKET		= 🚀
BOOK		= 📚
TRASH		= 🗑
SPINNER	= ⌛

# ============================== RULES ======================================= #

.PHONY: all clean fclean re

all: $(NAME)

$(NAME): $(OBJS)
	@echo "$(YELLOW)$(SPINNER) $(GEAR)  Linking...$(RESET)"
	@$(CXX) $(CXXFLAGS) -I$(INCDIR) -o $(NAME) $(OBJS)
	@echo "$(GREEN)$(CHECK)  $(ROCKET) Compilation successful!$(RESET)"
	@echo "$(CYAN)$(BOOK)  Output: $(NAME)$(RESET)"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	@echo "$(MAGENTA)$(GEAR)  Compiling $<...$(RESET)"
	@$(CXX) $(CXXFLAGS) -I$(INCDIR) -c $< -o $@
	@echo "$(GREEN)$(CHECK)  Object created: $@$(RESET)"

clean:
	@echo "$(YELLOW)$(TRASH)  Cleaning objects...$(RESET)"
	@rm -rf $(OBJDIR)
	@echo "$(GREEN)$(CHECK)  Clean done!$(RESET)"

fclean: clean
	@echo "$(RED)$(CROSS)  Removing $(NAME)...$(RESET)"
	@rm -f $(NAME)
	@echo "$(GREEN)$(CHECK)  Full clean done!$(RESET)"

re: fclean all

# ============================== HELP ======================================== #

help:
	@echo "$(CYAN)Available targets:$(RESET)"
	@echo "  $(GREEN)all$(RESET)    - Build the project"
	@echo "  $(YELLOW)clean$(RESET)  - Remove object files"
	@echo "  $(RED)fclean$(RESET)  - Remove all build artifacts"
	@echo "  $(MAGENTA)re$(RESET)     - Clean rebuild"
