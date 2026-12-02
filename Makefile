NAME		= minishell

CC			= cc
CFLAGS		= -Wall -Wextra -Werror
INCLUDES	= -Iinclude -Ilibft

GREEN		= \033[1;32m
YELLOW		= \033[1;33m
CYAN		= \033[1;36m
MAGENTA		= \033[1;35m
RED			= \033[1;31m
GRAY		= \033[0;90m
RESET		= \033[0m

LIBFT_DIR	= libft
LIBFT		= $(LIBFT_DIR)/libft.a
SUBMAKE		= $(MAKE) --no-print-directory -s -C $(LIBFT_DIR)

LDLIBS		= -lreadline

SRC_DIR		= src
OBJ_DIR		= obj
LIBFT_SRCS	= $(wildcard $(LIBFT_DIR)/*.c)

SRCS		= shell/main.c \
			  shell/signals.c \
			  shell/input.c \
			  shell/utils.c \
			  shell/errors.c \
			  shell/colors.c \
			  shell/free.c \
			  lexer/lexer.c \
			  lexer/lexer_utils.c \
			  parser/parser.c \
			  parser/parser_cmd.c \
			  heredoc/heredoc.c \
			  heredoc/heredoc_utils.c \
			  expand/expand.c \
			  expand/expand_dollar.c \
			  expand/expand_utils.c \
			  exec/exec_cmd.c \
			  exec/exec_external.c \
			  exec/exec_path.c \
			  exec/exec_pipe.c \
			  exec/exec_wait.c \
			  exec/redirs.c \
			  builtin/builtins.c \
			  builtin/builtin_echo.c \
			  builtin/builtin_cd.c \
			  builtin/builtin_cd_path.c \
			  builtin/builtin_pwd_env.c \
			  builtin/builtin_export.c \
			  builtin/builtin_export_print.c \
			  builtin/builtin_unset_exit.c \
			  env/env.c \
			  env/env_utils.c \
			  env/env_init.c

MAND_SRCS	= mandatory/lexer_ops.c \
			  mandatory/parser_line.c \
			  mandatory/exec_node.c \
			  mandatory/glob.c

BONUS_SRCS	= bonus/lexer_ops_bonus.c \
			  bonus/parser_line_bonus.c \
			  bonus/exec_node_bonus.c \
			  bonus/glob_bonus.c \
			  bonus/glob_utils_bonus.c

HEADERS		= include/minishell.h include/minishell_bonus.h $(LIBFT_DIR)/libft.h

OBJS		= $(addprefix $(OBJ_DIR)/, $(SRCS:.c=.o))
MAND_OBJS	= $(addprefix $(OBJ_DIR)/, $(MAND_SRCS:.c=.o))
BONUS_OBJS	= $(addprefix $(OBJ_DIR)/, $(BONUS_SRCS:.c=.o))

all: libft $(NAME)

libft:
	@$(SUBMAKE) fclean
	@$(SUBMAKE)

$(LIBFT): $(LIBFT_SRCS) $(LIBFT_DIR)/libft.h
	@$(SUBMAKE) fclean
	@$(SUBMAKE)

ifeq ($(wildcard $(NAME)),)
BONUS_FLAG	=
else
BONUS_FLAG	= $(wildcard .bonus)
endif

$(NAME): $(LIBFT) $(OBJS) $(MAND_OBJS) $(if $(BONUS_FLAG),FORCE)
	@nm $(LIBFT) >/dev/null 2>&1 || (printf "$(RED)libft.a unreadable — rebuild libft on this OS$(RESET)\n"; exit 1)
	@nm $(LIBFT) 2>/dev/null | grep -q ft_bzero || (printf "$(RED)libft.a has no ft_* symbols (stale Mac objects?) — run: rm -f libft/*.o libft/*.a obj/**/*.o && make$(RESET)\n"; exit 1)
	@$(CC) $(CFLAGS) $(OBJS) $(MAND_OBJS) $(LIBFT) $(LDLIBS) -o $(NAME)
	@rm -f .bonus
	@printf "$(MAGENTA)[minishell]$(RESET) $(GREEN)$(NAME) built (mandatory)$(RESET)\n"

bonus: libft $(if $(wildcard $(NAME)),,FORCE_BONUS) .bonus

FORCE_BONUS:
	@rm -f .bonus

.bonus: $(LIBFT) $(OBJS) $(BONUS_OBJS)
	@$(CC) $(CFLAGS) $(OBJS) $(BONUS_OBJS) $(LIBFT) $(LDLIBS) -o $(NAME)
	@touch .bonus
	@printf "$(MAGENTA)[minishell]$(RESET) $(GREEN)$(NAME) built (bonus)$(RESET)\n"

FORCE:

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	@mkdir -p $(dir $@)
	@printf "$(MAGENTA)[minishell]$(RESET) $(CYAN)compiling$(RESET) $(GRAY)%s$(RESET)\n" $<
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@$(SUBMAKE) clean
	@rm -rf $(OBJ_DIR)
	@printf "$(MAGENTA)[minishell]$(RESET) $(YELLOW)object files removed$(RESET)\n"

fclean:
	@$(SUBMAKE) fclean
	@rm -rf $(OBJ_DIR)
	@printf "$(MAGENTA)[minishell]$(RESET) $(YELLOW)object files removed$(RESET)\n"
	@rm -f $(NAME) .bonus
	@printf "$(MAGENTA)[minishell]$(RESET) $(RED)$(NAME) removed$(RESET)\n"

re: fclean all

.PHONY: all bonus clean fclean re libft FORCE FORCE_BONUS
