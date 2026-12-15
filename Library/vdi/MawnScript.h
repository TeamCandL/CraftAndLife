#pragma once
#include <filesystem>
#include <format>
#include <fstream>

#include <string>

namespace Mawn
{
	/// @brief 言語バージョン
	inline static const std::string MAWN_VERSION{ "1.3.2" };
}

#include <string>
#include <variant>

namespace Mawn
{
	/// @brief ポインターの型
	using Ptr = size_t;

	/// @brief ランタイム値の型
	using Value = std::variant<double, std::string, bool, Ptr>;
}

#include <string_view>
#include <vector>

#include <string>

#include <cstdint>

namespace Mawn
{
	/// @brief 各トークンの種類
	using TokenType = uint32_t;
	/// @brief 各トークンの種類
	enum TokenType_
	{
		TokenType_Unknown = 0,   ///< 未知の文字
		TokenType_Symbol,        ///< @main や /reload, /print などの記号コマンド
		TokenType_Identifier,    ///< main, this, count などの識別子
		TokenType_Operator,      ///< = などの演算子
		TokenType_Number,        ///< 0, 2, 3 などの数値
		TokenType_StringLiteral, ///< “...” などの文字列リテラル（補間表記含む）
		TokenType_OpenBracket,   ///< [
		TokenType_CloseBracket,  ///< ]
		TokenType_OpenParen,     ///< (
		TokenType_CloseParen,    ///< )
		TokenType_OpenBrace,     ///< {
		TokenType_CloseBrace,    ///< }
		TokenType_Newline,       ///< 改行
		TokenType_Eof            ///< 終端
	};
}

namespace Mawn
{
	/// @brief トークン
	struct Token
	{
		TokenType type{};     ///< トークンの種類
		std::string value{};  ///< トークンの値
		size_t line{};        ///< 行数
		size_t count{};       ///< 文字数
	};
}

namespace Mawn
{
	/// @brief 字句解析機
	class Tokenizer
	{
	public:
		/// @brief 初期化処理
		/// @param _source ソース
		Tokenizer(const std::string_view _source) :
			src{ _source }, pos{ 0 }, count{ 1 }, line{ 1 }
		{
		}

		/// @brief 解放処理
		~Tokenizer() = default;

		/// @brief トークン解析する
		/// @return 分解されたトークン
		std::vector<Token> Tokenize()
		{
			while (pos < src.length())
			{
				char c = Peek();

				// 1. 空白・タブのスキップ
				if (c == ' ' || c == '\t' || c == '\r')
				{
					Advance();
					continue;
				}

				// 2. 改行トークン
				if (c == '\n')
				{
					Advance();
					tokens_.push_back({ TokenType_Newline, "\n", line - 1, prevCount});

					continue;
				}

				// 3. 括弧・演算子類
				if (c == '(') { Advance(); AddToken(TokenType_OpenParen, "("); continue; }
				if (c == ')') { Advance(); AddToken(TokenType_CloseParen, ")"); continue; }
				if (c == '[') { Advance(); AddToken(TokenType_OpenBracket, "["); continue; }
				if (c == ']') { Advance(); AddToken(TokenType_CloseBracket, "]"); continue; }
				if (c == '{') { Advance(); AddToken(TokenType_OpenBrace, "{"); continue; }
				if (c == '}') { Advance(); AddToken(TokenType_CloseBrace, "}"); continue; }
				if (c == '=') { Advance(); AddToken(TokenType_Operator, "="); continue; }
				if (c == ':') { Advance(); AddToken(TokenType_Symbol, ":"); continue; }
				if (c == ',') { Advance(); AddToken(TokenType_Symbol, ","); continue; }

				// 4. '@' を独立した記号トークンとして切り出す
				if (c == '@')
				{
					Advance();
					AddToken(TokenType_Symbol, "@");
					continue;
				}

				// '^' を独立した記号トークンとして切り出す
				if (c == '^')
				{
					Advance();
					AddToken(TokenType_Symbol, "^");
					continue;
				}

				// 5. '/' から始まるコマンド (/print, /if など)
				if (c == '/')
				{
					size_t startLine = line;
					std::string value;
					value += Advance(); // '/' を追加

					while (pos < src.length())
					{
						char nextC = Peek();
						/*if (std::isalnum(static_cast<unsigned char>(nextC))
							|| nextC == '_' || nextC == '+' || nextC == '-'
							|| nextC == '>' || nextC == '<' || nextC == '*'
							|| nextC == '/' || nextC == '#' || nextC == '%'
							|| nextC == '!' || nextC == '&' || nextC == '|'
							|| nextC == '~' || nextC == '=' || nextC == '^'
							|| nextC == ':' || nextC == ';' || nextC == '@'
							)*/
						if (nextC != ' ' && nextC != '\t' && nextC != '\r' && nextC != '\n' && nextC != '\0')
						{
							value += Advance();
						}
						else
						{
							break;
						}
					}
					tokens_.push_back({ TokenType_Symbol, value, startLine, count });
					continue;
				}

				// 6. 文字列リテラル ("..." や $"...")
				if (c == '"' || c == '$')
				{
					size_t startLine = line;
					std::string value;
					bool isInterpolated = (c == '$');

					if (isInterpolated)
					{
						value += Advance(); // '$'
					}

					if (Peek() == '"')
					{
						value += Advance(); // 開始の '"'
						int braceDepth = 0;

						while (pos < src.length())
						{
							char ch = Peek();

							// エスケープ処理
							if (ch == '\\')
							{
								Advance(); // バックスラッシュを消費

								if (pos < src.length())
								{
									char escaped = Advance();
									value += escaped; // 次の文字だけを追加
								}

								continue;
							}

							if (isInterpolated)
							{
								if (ch == '{')
								{
									braceDepth++;
								}
								else if (ch == '}')
								{
									if (braceDepth > 0)
										braceDepth--;
								}
							}

							// 文字列の終端判定
							if (ch == '"' && braceDepth == 0)
							{
								value += Advance();
								break;
							}

							value += Advance();
						}

						tokens_.push_back({
							TokenType_StringLiteral,
							value,
							startLine,
							count
							});

						continue;
					}
				}

				// 7. 数値リテラル
				if (std::isdigit(static_cast<unsigned char>(c)) || c == '-')
				{
					size_t startLine = line;
					std::string value;
					while (pos < src.length() && (std::isdigit(static_cast<unsigned char>(Peek())) || Peek() == '.' || Peek() == '-'))
					{
						value += Advance();
					}
					tokens_.push_back({ TokenType_Number, value, startLine, count });
					continue;
				}

				// 8. 識別子 (main, count, player.hp などのドット参照含む)
				if (std::isalpha(static_cast<unsigned char>(c)) || c == '_')
				{
					size_t startLine = line;
					std::string value;
					while (pos < src.length() && (std::isalnum(static_cast<unsigned char>(Peek())) || Peek() == '_' || Peek() == '.'))
					{
						value += Advance();
					}
					tokens_.push_back({ TokenType_Identifier, value, startLine, count });
					continue;
				}

				// その他未知の文字
				size_t startLine = line;
				std::string unknownStr(1, Advance());
				tokens_.push_back({ TokenType_Unknown, unknownStr, startLine, count });
			}

			AddToken(TokenType_Eof, "<EOF>");
			return std::exchange(tokens_, {});
		}

	private:
		/// @brief トークンを追加する
		/// @param _type トークンの種類
		/// @param _value トークンの値
		void AddToken(const TokenType _type, const std::string& _value, const int64_t _lineOffset = 0)
		{
			tokens_.emplace_back(_type, _value, line + _lineOffset, count);
		}

		/// @brief 次の文字を取得だけする
		/// @return 次の文字
		char Peek() const
		{
			if (pos >= src.length()) return '\0';
			{
				return src[pos];
			}
		}

		/// @brief 次の文字を取得して進める
		/// @return 次の文字
		char Advance()
		{
			if (pos >= src.length())
			{
				return '\0';
			}
			
			prevCount = count;

			char c = src[pos++];
			if (c == '\n')
			{
				line++;
				count = 0;
			}
			count++;
			return c;
		}

	private:
		std::vector<Token> tokens_{};  ///< 分解したトークン
		std::string_view src{};        ///< ソース
		size_t line{ 0 };              ///< 読み取り行数
		size_t count{ 0 };             ///< 読み取り文字数
		size_t prevCount{ 0 };         ///< 読み取り文字数1つ前
		size_t pos{ 0 };               ///< 読み取り位置
	};
}

#include <iostream>

#include <functional>
#include <string>
#include <concepts>
#include <type_traits>
#include <vector>

#include <string>
#include <vector>
#include <memory>
#include <variant>

namespace Mawn
{
	// 前方宣言
	struct NumberLiteralAST;   ///< 数値リテラル
	struct StringLiteralAST;   ///< 文字列リテラル
	struct BooleanLiteralAST;  ///< 真偽値リテラル
	struct VariableAST;        ///< 変数参照
	struct ClauseAST;          ///< コマンド内の句 (/if の then/else とその中身)
	struct CallLocalAST;       ///< ローカル呼び出し @<式>
	struct MakeLocalAST;       ///< ローカル作成 ^<式>
	struct LamdaAST;           ///< サブルーチン定義 []<式>
	struct AssignAST;          ///< 代入 <式>=<式>
	struct BlockAST;           ///< ブロック ( ) や [ ]
	struct CallCmdAST;         ///< コマンド呼び出し /<コマンド名>
	struct ProgramAST;         ///< ソースコード全体のリスト
	struct DictLiteralAST;     ///< オブジェクト/テーブルリテラル { key: val, ... }
	struct Eof;                ///< ソースコード末端

	/// @brief 構文木ノードの総称
	using ASTNode = std::variant<
		NumberLiteralAST,
		StringLiteralAST,
		BooleanLiteralAST,
		VariableAST,
		ClauseAST,
		CallLocalAST,
		MakeLocalAST,
		LamdaAST,
		AssignAST,
		BlockAST,
		CallCmdAST,
		ProgramAST,
		DictLiteralAST,
		Eof
	>;

	/// @brief 数値リテラル
	struct NumberLiteralAST
	{
		double value{};
	};

	/// @brief 文字列リテラル
	struct StringLiteralAST
	{
		std::string prefix{};
		std::string value{};
	};

	/// @brief 真偽値リテラル true / false
	struct BooleanLiteralAST
	{
		bool value{};
	};

	/// @brief 変数
	struct VariableAST
	{
		std::string name{};
	};

	/// @brief 句ノード (例: then [ ... ], else [ ... ])
	struct ClauseAST
	{
		std::string word{};                  ///< "then", "else" など
		std::shared_ptr<ASTNode> body{};     ///< 句に紐づく値・ブロック・式
	};

	/// @brief ローカル呼び出し (@<式>)
	struct CallLocalAST
	{
		std::shared_ptr<ASTNode> expr{};
	};

	/// @brief ローカル作成 (^<式>)
	struct MakeLocalAST
	{
		std::shared_ptr<ASTNode> expr{};
	};

	struct LamdaParam
	{
		std::string name{};   ///< 仮引数名
		std::shared_ptr<ASTNode> defaultValue{};  ///< 既定値(なければ nullptr)
		std::string doc{};    ///< 説明
	};

	/// @brief サブルーチン定義 ([]<式>)
	struct LamdaAST
	{
		std::shared_ptr<ASTNode> expr{};
		std::vector<LamdaParam> params{};   ///< 末尾に追加(既存の { .expr = ... } はそのまま動く)
		std::string doc{};                        ///< ラムダ自体の説明(本体先頭の文字列)
	};

	/// @brief 代入式 (<式> = <式>)
	struct AssignAST
	{
		std::shared_ptr<ASTNode> target{};
		std::shared_ptr<ASTNode> value{};
	};

	/// @brief ブロック (<式...>)
	struct BlockAST
	{
		std::vector<ASTNode> statements{};
	};

	/// @brief コマンド呼び出し /<コマンド名> <?引数...>
	struct CallCmdAST
	{
		std::string callee{};
		std::vector<ASTNode> args{};
	};

	/// @brief プログラム <?式...>
	struct ProgramAST
	{
		std::vector<ASTNode> statements{};
	};

	/// @brief オブジェクトリテラル AST ({ key: val, ... })
	struct DictLiteralAST
	{
		std::vector<std::pair<std::string, std::shared_ptr<ASTNode>>> entries;
	};

	/// @brief ファイル終了
	struct Eof
	{
	};
}

namespace Mawn
{
	enum class SyntaxParserCommandExpectedType
	{
		CommandName,
		Argument,
		Keyword
	};
}

#include <string>

namespace Mawn
{
	struct SyntaxParserCommandStep
	{
		SyntaxParserCommandExpectedType type;
		std::string keyword{};
	};
}

namespace Mawn
{
	struct CallCmdAST;
	class IEvaluator;
	struct Config;

	template <typename Func>
	concept CallCmdInvocable =
		std::invocable<Func, const CallCmdAST&, IEvaluator&, const Config&>&&
		std::convertible_to<
		std::invoke_result_t<Func, const CallCmdAST&, IEvaluator&, const Config&>,
		Value
		>;

	/// @brief コマンドバンドル
	struct CommandBundle
	{
		using Type = Mawn::SyntaxParserCommandExpectedType;
		using Step = Mawn::SyntaxParserCommandStep;
		using Callback = std::function<Value(const CallCmdAST&, IEvaluator&, const Config&)>;

		CommandBundle() = default;
		~CommandBundle() = default;
	
		CommandBundle(std::string kw, std::vector<Step> st, Callback cb):
			keyword{ std::move(kw) },
			steps{ std::move(st) },
			onCalled{ std::move(cb) }
		{}

		std::string keyword{};
		std::vector<Step> steps{ { Type::CommandName } };
		Callback onCalled{};
	};
}

namespace Mawn
{
	/// @brief 実行の設定
	struct Config
	{
		bool useDebug{ false };           ///< デバッグモード true / false
		bool isReadonly{ false };         ///< 構文の読み取り専用 true / false
		bool isHideFinishValue{ false };  ///< 終了値を隠すか true / false
		bool isDumpOnRuntimeError{ true };  ///< エラー発生時にメモリ内容をダンプするか true / false
		bool utf8Mode{ true };  ///< UTF-8モード true / false

		std::vector<CommandBundle> commandBundles{};  ///< コマンドバンドル

		std::ostream& os{ std::cout };       ///< 出力先
		std::istream& is{ std::cin };        ///< 入力元
		std::ostream& osDebug{ std::cout };  ///< 出力先

	};
}

#include <vector>
#include <optional>

#include <vector>
#include <unordered_map>
#include <format>
#include <ostream>
#include <utility>

#include <unordered_map>
#include <string_view>
#include <vector>

namespace Mawn
{
	/// @brief コマンドテーブル
	using CommandTable = std::unordered_map<std::string_view, CommandBundle>;
}

#include <vector>
#include <utility>
#include <string>
#include <optional>
#include <algorithm>

namespace Mawn
{
	/// @brief コマンドバンドル生成
	class CommandBundlesBuilder
	{
	public:
		/// @brief ビルダー作成
		/// @return ビルダー
		inline static CommandBundlesBuilder Make()
		{
			return CommandBundlesBuilder{};
		}

	public:
		/// @brief デストラクタ
		~CommandBundlesBuilder() = default;

		/// @brief コマンドを追加登録する
		/// @tparam Func 実行時のコールバック関数
		/// @param _commandName コマンド名 ※スラッシュをつけて
		/// @param _onCallFunc 実行時のコールバック
		/// @param _argsCount 引数の数 (nullopt可能)
		/// @return 自身の参照
		template <CallCmdInvocable Func>
		CommandBundlesBuilder& Add(
			const std::string& _commandName,
			Func&& _onCallFunc,
			const std::optional<size_t> _argsCount)
		{
			std::vector<CommandBundle::Step> steps{ { CommandBundle::Type::CommandName } };

			if (_argsCount.has_value())
			{
				for (size_t i = 0; i < *_argsCount; i++)
				{
					steps.push_back({ CommandBundle::Type::Argument });
				}
			}

			CommandBundle::Callback fn = std::forward<Func>(_onCallFunc);
			commands.emplace_back(
				_commandName,
				std::move(steps),
				std::move(fn));

			return *this;
		}

		/// @brief 作成！
		/// @return 作成されたコマンドバンドルたち
		std::vector<CommandBundle> Build()
		{
			return std::exchange(commands, {});
		}

	private:
		/// @brief コンストラクタ
		CommandBundlesBuilder() = default;

	private:
		std::vector<CommandBundle> commands{};  ///< 作成中のコマンドたち
	};
}

namespace Mawn
{
	class Command
	{
		friend class SyntaxParserCommandChecker;
		friend class ASTCommandEvaluater;

	public:
		static Command Make(std::vector<CommandTable>&& _tables, const Config& _config);

		~Command() = default;

		/// @brief 構文解析用コマンドチェッカー
		/// @return 構文解析用コマンドチェッカー
		SyntaxParserCommandChecker SyntaxParseChecker();

		ASTCommandEvaluater ASTEvaluater();

	private:
		Command(CommandTable&& _table, const Config& _config) :
			table{ std::move(_table) },
			config{ _config }
		{
		}

	private:
		CommandTable table;
		const Config& config{};
	};
}

#include <stdexcept>

namespace Mawn
{
	/// @brief 構文エラー
	class ErrorSyntax : public std::runtime_error
	{
	public:
		/// @brief コンストラクタ
		/// @param _message メッセージ
		/// @param _line 行数
		ErrorSyntax(const std::string& _message, const size_t _line, const size_t _count) :
			std::runtime_error(_message),
			line{ _line },
			count{ _count }
		{
		}

		size_t line{};   ///< 行数
		size_t count{};  ///< 文字数
	};
}

#include <string_view>
#include <string>
#include <vector>
#include <unordered_map>

//namespace
//{
//	using Step = Mawn::SyntaxParserCommandStep;
//	using Type = Mawn::SyntaxParserCommandExpectedType;
//
//	const std::unordered_map<std::string_view, std::vector<Step>>& GetCommandTable()
//	{
//		static const std::unordered_map<std::string_view, std::vector<Step>> table
//		{
//			{ "/reload", { { Type::CommandName } } },
//			{ "/run", { { Type::CommandName } } },
//			{ "/memget", { { Type::CommandName }, { Type::Argument } } },
//			{ "/++", { { Type::CommandName }, { Type::Argument } } },
//			{ "/--", { { Type::CommandName }, { Type::Argument } } },
//			{ "/memset", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/print", { { Type::CommandName }, { Type::Argument } } },
//			{ "/output", { { Type::CommandName }, { Type::Argument } } },
//			{ "/input", { { Type::CommandName } } },
//
//			// 四則演算コマンドを追加（引数2つ）
//			{ "/add", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/+", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/sub", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/-", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/mul", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/*", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/div", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "//", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			// 論理演算
//			{ "/and", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/&", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/or", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/|", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/!", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/not", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/equals", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/=", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/>", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/<", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/<=", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/>=", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/mod", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/%", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/pow", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/^", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/abs", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/round-up", { { Type::CommandName }, { Type::Argument } } },
//			{ "/round", { { Type::CommandName }, { Type::Argument } } },
//			{ "/round-down", { { Type::CommandName }, { Type::Argument }} },
//
//			{ "/root", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/sin", { { Type::CommandName }, { Type::Argument } } },
//			{ "/cos", { { Type::CommandName }, { Type::Argument } } },
//			{ "/tan", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/asin", { { Type::CommandName }, { Type::Argument } } },
//			{ "/acos", { { Type::CommandName }, { Type::Argument } } },
//			{ "/atan", { { Type::CommandName }, { Type::Argument } } },
//			{ "/atan2", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/ln", { { Type::CommandName }, { Type::Argument } } },
//			{ "/log", { { Type::CommandName }, { Type::Argument } } },
//			{ "/e^", { { Type::CommandName }, { Type::Argument } } },
//			{ "/10^", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/join", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/at", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/length", { { Type::CommandName }, { Type::Argument } } },
//			{ "/size", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/includes", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/indexOf", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//
//			{ "/time", { { Type::CommandName } } },
//			{ "/rand", { { Type::CommandName }, { Type::Argument } } },
//
//			{ "/loop", { { Type::CommandName }, { Type::Argument }, { Type::Argument } } },
//			{ "/loop:", { { Type::CommandName }, { Type::Argument } } },
//			{ "/if", { { Type::CommandName } } },
//
//			{ "/continue", { { Type::CommandName }, { Type::Argument } } },
//			{ "/continue:", { { Type::CommandName } } },
//
//			{ "/break", { { Type::CommandName },  { Type::Argument } } },
//			{ "/break:", { { Type::CommandName } } },
//
//			{ "/return", { { Type::CommandName }, { Type::Argument } } },
//			{ "/return:", { { Type::CommandName } } },
//		};
//		return table;
//	}
//}

namespace Mawn
{
	class SyntaxParserCommandChecker
	{
		// /if コマンド専用の状態追跡
		enum class IfState
		{
			ExpectingCond,          ///< 条件式待ち
			ExpectingKeywordOrEnd,  ///< "then"/"else"または終了待ち
			ExpectingThenExpr,      ///< thenの後の式待ち（必須）
			ExpectingElseExpr,      ///< elseの後の式待ち（必須）
			Completed               ///< 完全終了
		};
	public:
		explicit SyntaxParserCommandChecker(
			Command& _command) :
			command{ _command }
		{}
		~SyntaxParserCommandChecker() = default;

		bool Consume(const Token _token)
		{
			// 1. コマンド名の判定と初期化
			if (!initialized)
			{
				initialized = true;
				if (_token.value == "/if")
				{
					isIfCommand = true;
					ifState = IfState::ExpectingCond; // 次は条件式
					return false; // まだ終わらない！
				}

				// 全コマンドを検索
				auto itr = command.table.find(_token.value);
				if (itr != command.table.end())
				{
					currentSteps = itr->second.steps;
					stepIndex = 1;
				}
				else
				{
					if (*(_token.value.begin()) == '/')
					{
						throw ErrorSyntax{ std::format("コマンド「{}」は存在しません。", _token.value), _token.line, _token.count };
					}
				}

				// オリジナルコマンドを検索
				/*auto itr = originalTable.find(_token);
				if (itr != originalTable.end())
				{
					currentSteps = itr->second;
					stepIndex = 1;
				}
				else
				{
					const auto& table = GetCommandTable();
					auto it = table.find(_token);
					if (it != table.end())
					{
						currentSteps = it->second;
						stepIndex = 1;
					}
					else
					{
						currentSteps = { { Type::CommandName }, { Type::Argument } };
						stepIndex = 1;
					}
				}*/
				return stepIndex >= currentSteps.size();
			}

			// 2. /if コマンド専用の判定
			if (isIfCommand)
			{
				switch (ifState)
				{
				case IfState::ExpectingCond:
					// 条件式を受け取った -> 次は then / else を探す
					ifState = IfState::ExpectingKeywordOrEnd;
					return false; // 「then」や「else」が続く可能性があるのでまだ終わらない！

				case IfState::ExpectingKeywordOrEnd:
					if (_token.value == "then")
					{
						ifState = IfState::ExpectingThenExpr; // thenが来たので次は絶対式！
						return false;
					}
					else if (_token.value == "else")
					{
						ifState = IfState::ExpectingElseExpr; // elseが来たので次は絶対式！
						return false;
					}
					else
					{
						// then でも else でもないトークン（別のコマンド等）が来たので、ここで /if を終了
						ifState = IfState::Completed;
						return true;
					}

				case IfState::ExpectingThenExpr:
					// then の後の式を受け取った -> 次は else か 終了
					ifState = IfState::ExpectingKeywordOrEnd;
					return false; // まだ「else」が来るかもしれないので終わらない！

				case IfState::ExpectingElseExpr:
					// else の後の式を受け取った -> /if は完全終了！
					ifState = IfState::Completed;
					return true;

				case IfState::Completed:
					return true;
				}
			}

			// 3. 通常コマンドの処理
			if (stepIndex >= currentSteps.size()) return true;

			stepIndex++;
			return stepIndex >= currentSteps.size();
		}

		bool IsComplete() const
		{
			if (isIfCommand)
			{
				// 文法として成立しているか？
				// 「条件式直後」「thenの式消化後」「elseの式消化後（Completed）」ならOK！
				// 「then」や「else」を読んだ直後（式未消化）の段階では false になる。
				return ifState == IfState::ExpectingKeywordOrEnd || ifState == IfState::Completed;
			}

			return stepIndex >= currentSteps.size();
		}

		// Command.h の SyntaxParserCommandChecker クラス内に追加

		bool IsExpectingKeywordOrEnd() const
		{
			return isIfCommand && ifState == IfState::ExpectingKeywordOrEnd;
		}

		void NotifyExprParsed()
		{
			if (isIfCommand)
			{
				if (ifState == IfState::ExpectingCond ||
					ifState == IfState::ExpectingThenExpr)
				{
					ifState = IfState::ExpectingKeywordOrEnd;
				}
				else if (ifState == IfState::ExpectingElseExpr)
				{
					ifState = IfState::Completed;
				}
			}
		}

	private:
		Command& command;
		std::vector<CommandBundle::Step> currentSteps{};
		size_t stepIndex{ 0 };
		bool initialized{ false };

		bool isIfCommand{ false };
		IfState ifState{ IfState::ExpectingCond };
	};
}

namespace Mawn
{
	class SyntaxParser
	{
	public:
		SyntaxParser(
			const std::vector<Token>& _tokens,
			Command& _command) :
			tokens{ _tokens },
			command{ _command },
			pos{ 0 }
		{
		}
		~SyntaxParser() = default;

		ASTNode Parsing() { return ASTProgram(); }

	private:
		Token Peek() const
		{
			size_t tempPos = pos;
			while (tempPos < tokens.size() && tokens[tempPos].type == TokenType_Newline)
			{
				tempPos++;
			}
			if (tempPos >= tokens.size())
			{
				return { .type = TokenType_Eof, .value = "<EOF>" };
			}
			return tokens[tempPos];
		}
		Token Advance()
		{
			while (pos < tokens.size() && tokens[pos].type == TokenType_Newline)
			{
				pos++;
			}
			if (pos >= tokens.size())
			{
				return { .type = TokenType_Eof, .value = "<EOF>" };
			}
			return tokens[pos++];
		}
		Token Consume(char expectedPrefix, const std::string& errorMessage)
		{
			Token token = Peek();
			if (token.value.empty() || token.value.front() != expectedPrefix)
			{
				throw ErrorSyntax{ errorMessage, token.line, token.count };
			}
			return Advance();
		}

#pragma region AST解決関数
		NumberLiteralAST ASTNumberLiteral()
		{
			Token token = Advance();
			try
			{
				return { .value = std::stod(token.value) };
			}
			catch (...)
			{
				throw ErrorSyntax{ "数値フォーマットエラー: " + token.value, token.line, token.count };
			}
		}

		ASTNode ASTStringLiteral()
		{
			Token token = Advance();
			StringLiteralAST ast{};

			bool isInterpolated = (!token.value.empty() && token.value.front() == '$');

			size_t firstQuote = token.value.find('"');
			size_t lastQuote = token.value.rfind('"');

			std::string rawContent;
			if (firstQuote != std::string::npos && lastQuote != std::string::npos && firstQuote < lastQuote)
			{
				size_t contentPos = firstQuote + 1;
				size_t contentLength = lastQuote - contentPos;
				rawContent = token.value.substr(contentPos, contentLength);
			}
			else
			{
				rawContent = token.value;
			}

			if (!isInterpolated)
			{
				return StringLiteralAST{ .prefix = "", .value = rawContent };
			}

			std::vector<ASTNode> parts;
			size_t pos = 0;

			auto isEscapedAt = [&](size_t idx) -> bool
				{
					size_t backslashes = 0;
					while (idx > backslashes && rawContent[idx - 1 - backslashes] == '\\')
					{
						++backslashes;
					}
					return (backslashes % 2) == 1;
				};

			// 通常テキスト部分：\( -> (, \) -> ), \\ -> \ のようにエスケープを解く
			auto unescapeLiteralText = [](std::string_view _str) -> std::string
				{
					std::string result;
					result.reserve(_str.size());

					for (size_t i = 0; i < _str.size(); ++i)
					{
						if (_str[i] == '\\' && i + 1 < _str.size())
						{
							char next = _str[i + 1];
							if (next == '(' || next == ')' || next == '\\')
							{
								result.push_back(next);
								++i;
								continue;
							}
						}
						result.push_back(_str[i]);
					}

					return result;
				};

			while (pos < rawContent.length())
			{
				// エスケープされていない '(' を探す
				size_t openBrace = std::string::npos;
				for (size_t i = pos; i < rawContent.size(); ++i)
				{
					if (rawContent[i] == '(' && !isEscapedAt(i))
					{
						openBrace = i;
						break;
					}
				}

				if (openBrace == std::string::npos)
				{
					std::string text = rawContent.substr(pos);
					if (!text.empty())
					{
						parts.push_back(StringLiteralAST{ .prefix = "", .value = unescapeLiteralText(text) });
					}
					break;
				}

				if (openBrace > pos)
				{
					std::string text = rawContent.substr(pos, openBrace - pos);
					if (!text.empty())
					{
						parts.push_back(StringLiteralAST{ .prefix = "", .value = unescapeLiteralText(text) });
					}
				}

				// 対応するエスケープされていない ')' を探す
				size_t closeBrace = std::string::npos;
				int depth = 0;
				for (size_t i = openBrace; i < rawContent.size(); ++i)
				{
					if (isEscapedAt(i))
					{
						continue;
					}

					if (rawContent[i] == '(')
					{
						++depth;
					}
					else if (rawContent[i] == ')')
					{
						--depth;
						if (depth == 0)
						{
							closeBrace = i;
							break;
						}
					}
				}

				if (depth > 0 || closeBrace == std::string::npos)
				{
					throw ErrorSyntax
					{
						"文字列埋め込みの開始記号'('が閉じられていません。文字として表示するにはバックスラッシュをつけてエスケープしてください。",
						token.line,
						token.count
					};
				}

				std::string exprCode = rawContent.substr(openBrace + 1, closeBrace - openBrace - 1);

				Tokenizer exprTokenizer{ exprCode };
				auto exprTokens = exprTokenizer.Tokenize();
				SyntaxParser exprParser{ exprTokens, command };
				parts.push_back(exprParser.Parsing());

				pos = closeBrace + 1;
			}

			if (parts.empty())
			{
				return StringLiteralAST{ .prefix = "", .value = "" };
			}

			ASTNode current = parts[0];
			for (size_t i = 1; i < parts.size(); ++i)
			{
				CallCmdAST joinCmd{};
				joinCmd.callee = "/join";
				joinCmd.args.push_back(current);
				joinCmd.args.push_back(parts[i]);
				current = joinCmd;
			}

			return current;
		}

		BooleanLiteralAST ASTBooleanLiteral()
		{
			Token token = Advance();
			return { .value = (token.value == "true") };
		}

		VariableAST ASTVariable()
		{
			Token token = Advance();
			return { .name = token.value };
		}

		ClauseAST ASTClause()
		{
			Token keywordToken = Advance();
			ClauseAST clause{};
			clause.word = keywordToken.value;
			clause.body = std::make_shared<ASTNode>(ASTExpression());
			return clause;
		}

		CallLocalAST ASTCallLocal()
		{
			Consume('@', "@ が必要です");
			return CallLocalAST
			{
				.expr = std::make_shared<ASTNode>(ASTExpression())
			};
		}

		MakeLocalAST ASTMakeLocal()
		{
			Consume('^', "^ が必要です");
			return MakeLocalAST
			{
				.expr = std::make_shared<ASTNode>(ASTExpression())
			};
		}
		
		bool IsParamListAhead() const
		{
			auto next = [&](size_t from) { return GetNextNonNewlineIndex(tokens, from, 0); };

			size_t i0 = next(pos);
			size_t i1 = next(i0 + 1);
			if (i1 >= tokens.size() || tokens[i0].type != TokenType_Identifier)
			{
				return false;
			}

			// 形1: name : "説明"
			if (tokens[i1].value == ":")
			{
				return true;
			}

			// 形2: name = <リテラル1個> : "説明"
			if (tokens[i1].value != "=")
			{
				return false;
			}
			size_t i2 = next(i1 + 1);
			size_t i3 = next(i2 + 1);
			if (i3 >= tokens.size())
			{
				return false;
			}

			const Token& lit = tokens[i2];
			const bool isLiteral =
				lit.type == TokenType_Number ||
				lit.type == TokenType_StringLiteral ||
				(lit.type == TokenType_Identifier && (lit.value == "true" || lit.value == "false"));

			return isLiteral && tokens[i3].value == ":";
		}

		LamdaAST ASTLamda()
		{
			LamdaAST ast = ASTLamdaCore();
			ExtractLamdaDoc(ast);
			return ast;
		}

		static void ExtractLamdaDoc(LamdaAST& ast)
		{
			if (!ast.expr) return;

			auto* pBlock = std::get_if<BlockAST>(ast.expr.get());
			if (!pBlock || pBlock->statements.size() < 2) return;

			auto* pStr = std::get_if<StringLiteralAST>(&pBlock->statements.front());
			if (!pStr) return;

			ast.doc = pStr->value;
			pBlock->statements.erase(pBlock->statements.begin());   // 実行時に評価されないよう除く
		}

		LamdaAST ASTLamdaCore()
		{
			Consume('[', "ラムダ定義の開始 '[' が必要です");

			// ★ 仮引数リスト付き: [ elem : "説明" ] / [ n = 0 : "説明" ]
			if (IsParamListAhead())
			{
				std::vector<LamdaParam> params;
				while (Peek().value != "]")
				{
					Token name = Advance();
					LamdaParam param{ .name = name.value };

					if (Peek().value == "=")
					{
						Advance();
						param.defaultValue = std::make_shared<ASTNode>(ASTExpression());
					}

					Consume(':', "仮引数の説明 ': \"説明\"' が必要です");

					if (Peek().type != TokenType_StringLiteral)
					{
						throw ErrorSyntax{ "仮引数の説明は文字列で書いてください。", name.line, name.count };
					}
					ASTNode docNode = ASTStringLiteral();
					const auto* pDoc = std::get_if<StringLiteralAST>(&docNode);
					if (!pDoc)
					{
						throw ErrorSyntax{ "仮引数の説明に文字列補間は使えません。", name.line, name.count };
					}
					param.doc = pDoc->value;

					params.push_back(std::move(param));
					if (Peek().value == ",") Advance();   // 区切りは任意(改行でも可)
				}
				Consume(']', "ラムダ定義の閉じ ']' が必要です");

				if (Peek().value != "(")
				{
					throw ErrorSyntax{ "仮引数のあるラムダには本体 '( ... )' が必要です。", Peek().line, Peek().count };
				}
				return { .expr = std::make_shared<ASTNode>(ASTBlock()), .params = std::move(params) };
			}

			ASTNode exprNode;
			bool hasExpr = false;

			// ']' が来るまでの中身（式やブロック）をパースする
			if (Peek().value != "]")
			{
				exprNode = ASTExpression();
				hasExpr = true;
			}

			Consume(']', "ラムダ定義の閉じ ']' が必要です");

			// パターン1: `[ ( ... ) ]` のように `[` と `]` の中に中身があった場合
			if (hasExpr)
			{
				return { .expr = std::make_shared<ASTNode>(exprNode) };
			}

			// パターン2: `[]( ... )` のように `]` の直後に `(` が続く場合
			if (Peek().value == "(")
			{
				ASTNode blockNode = ASTBlock();
				return { .expr = std::make_shared<ASTNode>(blockNode) };
			}

			// パターン3: 本体が存在しない空のラムダ `[]`
			return { .expr = nullptr };
		}

		DictLiteralAST ASTDictLiteral()
		{
			Consume('{', "オブジェクト定義の開始 '{' が必要です");
			DictLiteralAST ast{};

			while (Peek().value != "}")
			{
				Token keyToken = Advance();
				Consume(':', "キーの直後に ':' が必要です");

				ASTNode valueNode = ASTExpression();
				ast.entries.push_back({ keyToken.value, std::make_shared<ASTNode>(valueNode) });

				if (Peek().value == ",") Advance();
			}

			Consume('}', "オブジェクト定義の閉じ '}' が必要です");
			return ast;
		}

		AssignAST ASTAssign(std::optional<ASTNode> target = std::nullopt)
		{
			if (target.has_value())
			{
				Consume('=', "代入式には '=' が必要です。");
				ASTNode valueNode = ASTExpression();

				return {
					.target = std::make_shared<ASTNode>(target.value()),
					.value = std::make_shared<ASTNode>(valueNode)
				};
			}

			Token token = Peek();
			if (!token.value.empty() && token.value.front() == '=')
			{
				Advance();
				return {
					.target = nullptr,
					.value = std::make_shared<ASTNode>(ASTExpression())
				};
			}

			throw ErrorSyntax{ "不正な代入構文です。", token.line, token.count };
		}

		BlockAST ASTBlock()
		{
			Consume('(', "ブロックは '(' で始まります");
			BlockAST ast{};

			while (true)
			{
				Token token = Peek();
				if (token.type == TokenType_Eof || (!token.value.empty() && token.value.front() == ')'))
				{
					break;
				}
				ast.statements.emplace_back(ASTExpression());
			}

			Consume(')', "ブロックは ')' で閉じます");
			return ast;
		}

		CallCmdAST ASTCallCmd()
		{
			CallCmdAST ast{};
			Token token = Consume('/', "コマンドは '/' で始まります");

			SyntaxParserCommandChecker cmdChecker = command.SyntaxParseChecker();
			ast.callee = token.value;

			bool isEnd = cmdChecker.Consume(token);

			while (!isEnd)
			{
				Token currentToken = Peek();

				if (currentToken.type == TokenType_Eof || currentToken.value == ")" || currentToken.value == "]" || currentToken.value == "}")
				{
					break;
				}

				if (currentToken.value == "then" || currentToken.value == "else")
				{
					isEnd = cmdChecker.Consume(currentToken);
					ast.args.push_back(ASTClause());
					cmdChecker.NotifyExprParsed();

					Token nextToken = Peek();
					if (nextToken.value != "then" && nextToken.value != "else")
					{
						if (cmdChecker.IsComplete() || cmdChecker.IsExpectingKeywordOrEnd())
						{
							break;
						}
					}
					continue;
				}

				if (cmdChecker.IsExpectingKeywordOrEnd() && currentToken.value != "then" && currentToken.value != "else")
				{
					break;
				}

				ast.args.push_back(ASTExpression());
				isEnd = cmdChecker.Consume(currentToken);
				cmdChecker.NotifyExprParsed();
			}

			if (!cmdChecker.IsComplete())
			{
				throw ErrorSyntax
				{
					"コマンド '" + ast.callee + "' の引数・構文が不正です。",
					token.line,
					token.count,
				};
			}

			return ast;
		}

		ProgramAST ASTProgram()
		{
			ProgramAST ast{};
			while (Peek().type != TokenType_Eof)
			{
				ast.statements.emplace_back(ASTExpression());
			}
			return ast;
		}

		ASTNode ASTExpression()
		{
			Token token = Peek();

			if (token.type == TokenType_Eof || token.value.empty())
			{
				throw ErrorSyntax{ "予期しないEOF（ファイル末尾）に達しました。", token.line, token.count };
			}

			if (token.value == "@" || token.value == "^")
			{
				ASTNode localNode;
				if (token.value == "@")
				{
					localNode = ASTCallLocal();
				}
				else
				{
					localNode = ASTMakeLocal();
				}

				size_t nextPos = GetNextNonNewlineIndex(tokens, pos, 0);

				if (nextPos < tokens.size() && tokens[nextPos].value == "=")
				{
					return ASTAssign(localNode);
				}

				return localNode;
			}

			if (token.type == TokenType_Identifier)
			{
				size_t actualCurrentPos = GetNextNonNewlineIndex(tokens, pos, 0);
				size_t actualNextPos = GetNextNonNewlineIndex(tokens, actualCurrentPos + 1, 0);

				if (actualNextPos < tokens.size() && tokens[actualNextPos].value == "=")
				{
					ASTNode varNode = ASTVariable();
					return ASTAssign(varNode);
				}

				if (token.value == "true" || token.value == "false")
				{
					return ASTBooleanLiteral();
				}

				return ASTVariable();
			}

			switch (token.type)
			{
			case TokenType_OpenParen:    // `(`
				return ASTBlock();

			case TokenType_OpenBracket:  // `[`
				return ASTLamda();

			case TokenType_OpenBrace:    // `{`
				return ASTDictLiteral();

			case TokenType_Number:       // 数値
				return ASTNumberLiteral();

			case TokenType_StringLiteral:// 文字列リテラル
				return ASTStringLiteral();

			default:
				break;
			}

			char frontC = token.value.front();
			switch (frontC)
			{
			case '=':
				return ASTAssign();

			case '/':
				return ASTCallCmd();

			case '$':
			case '"':
				return ASTStringLiteral();

			case '{':
				return ASTDictLiteral();

			default:
				break;
			}

			if (frontC >= '0' && frontC <= '9')
			{
				return ASTNumberLiteral();
			}

			return ASTVariable();
		}
#pragma endregion

	private:
		static size_t GetNextNonNewlineIndex(const std::vector<Mawn::Token>& tokens, size_t startPos, size_t offset)
		{
			size_t current = startPos;
			size_t count = 0;
			while (current < tokens.size())
			{
				if (tokens[current].type != Mawn::TokenType_Newline)
				{
					if (count == offset)
					{
						return current;
					}
					count++;
				}
				current++;
			}
			return tokens.size();
		}

	private:
		size_t pos{ 0 };
		Command& command;        ///< コマンド専門
		const std::vector<Token>& tokens;  ///< 分解したトークン
		
	};
}

#include <stdexcept>

namespace Mawn
{
	/// @brief コマンドエラー
	class ErrorCommand : public std::runtime_error
	{
	public:
		/// @brief コンストラクタ
		/// @param _message メッセージ
		ErrorCommand(const std::string& _message) :
			std::runtime_error(_message)
		{}
	};
}

#include <stdexcept>

namespace Mawn
{
	/// @brief ランタイムエラー
	class ErrorRuntime : public std::runtime_error
	{
	public:
		/// @brief コンストラクタ
		/// @param _message メッセージ
		ErrorRuntime(const std::string& _message) :
			std::runtime_error(_message)
		{
		}
	};
}

#include <stdexcept>

namespace Mawn
{
	/// @brief ロジックエラー
	class ErrorLogic : public std::runtime_error
	{
	public:
		/// @brief コンストラクタ
		/// @param _message メッセージ
		ErrorLogic(const std::string& _message) :
			std::runtime_error(_message)
		{
		}
	};
}

#include <ostream>

namespace Mawn
{
	/// @brief ASTを表示するためのやつ
	struct ASTPrinter
	{
		ASTPrinter(std::ostream& _os, const int _indentLevel = 0) :
			os{ _os },
			indentLevel{ _indentLevel }
		{
		}

		void PrintIndent() const
		{
			for (int i = 0; i < indentLevel; ++i)
			{
				os << "  ";
			}
		}

		void operator()(const NumberLiteralAST& node) const
		{
			PrintIndent();
			os << "[NumberLiteral] " << node.value << "\n";
		}

		void operator()(const StringLiteralAST& node) const
		{
			PrintIndent();
			os << "[StringLiteral] prefix: \"" << node.prefix << "\", value: \"" << node.value << "\"\n";
		}

		void operator()(const BooleanLiteralAST& node) const
		{
			PrintIndent();
			os << "[BooleanLiteral] " << (node.value ? "true" : "false") << "\n";
		}

		void operator()(const VariableAST& node) const
		{
			PrintIndent();
			os << "[Variable] " << node.name << "\n";
		}

		void operator()(const ClauseAST& node) const
		{
			PrintIndent();
			os << "[Clause] " << node.word << "\n";
			if (node.body)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, *node.body);
			}
		}

		void operator()(const CallLocalAST& node) const
		{
			PrintIndent();
			os << "[CallLocal] @\n";
			if (node.expr)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, *node.expr);
			}
		}

		void operator()(const MakeLocalAST& node) const
		{
			PrintIndent();
			os << "[MakeLocal] ^\n";
			if (node.expr)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, *node.expr);
			}
		}

		void operator()(const LamdaAST& node) const
		{
			PrintIndent();
			os << "[Lamda] []\n";
			if (node.expr)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, *node.expr);
			}
		}

		// 追加: DictLiteralAST (オブジェクト/辞書リテラル) の描画
		void operator()(const DictLiteralAST& node) const
		{
			PrintIndent();
			os << "[DictLiteral] {\n";
			for (const auto& [key, val] : node.entries)
			{
				PrintIndent();
				os << "  Key: " << key << "\n";
				std::visit(ASTPrinter{ os, indentLevel + 2 }, *val);
			}
			PrintIndent();
			os << "}\n";
		}

		void operator()(const AssignAST& node) const
		{
			PrintIndent();
			os << "[Aosign] =\n";

			PrintIndent();
			os << "  Target:\n";
			if (node.target)
			{
				std::visit(ASTPrinter{ os, indentLevel + 2 }, *node.target);
			}
			else
			{
				PrintIndent();
				os << "    (Implicit Target)\n";
			}

			PrintIndent();
			os << "  Value:\n";
			if (node.value)
			{
				std::visit(ASTPrinter{ os, indentLevel + 2 }, *node.value);
			}
		}

		void operator()(const BlockAST& node) const
		{
			PrintIndent();
			os << "[Block] (\n";
			for (const auto& stmt : node.statements)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, stmt);
			}
			PrintIndent();
			os << ")\n";
		}

		void operator()(const CallCmdAST& node) const
		{
			PrintIndent();
			os << "[CallCmd] " << node.callee << "\n";
			for (size_t i = 0; i < node.args.size(); ++i)
			{
				PrintIndent();
				os << "  Arg[" << i << "]:\n";
				std::visit(ASTPrinter{ os, indentLevel + 2 }, node.args[i]);
			}
		}

		void operator()(const ProgramAST& node) const
		{
			PrintIndent();
			os << "[Program]\n";
			for (const auto& stmt : node.statements)
			{
				std::visit(ASTPrinter{ os, indentLevel + 1 }, stmt);
			}
		}

		void operator()(const Eof&) const
		{
			PrintIndent();
			os << "[EOF]\n";
		}

	private:
		int indentLevel{};
		std::ostream& os;
	};
}

namespace Mawn
{
	/// @brief コマンドバンドルたちをコマンドテーブルに変換する
	/// @param _bundles コマンドバンドルたち
	/// @return コマンドテーブル
	inline static CommandTable ConvertToCommandTable(const std::vector<CommandBundle>& _bundles)
	{
		CommandTable table{};

		for (auto& bundle : _bundles)
		{
			table[bundle.keyword] = bundle;
		}

		return table;
	}
}

#include <unordered_map>
#include <chrono>
#include <cassert>

#include <random>
#include <string>
#include <format>
#include <sstream>

namespace Mawn::AST
{
	/// @brief 乱数生成するやつ
	class SmartRand
	{
	private:
		std::mt19937 rng;

	public:
		SmartRand() : rng(std::random_device{}()) {}

		double generate(double max_val)
		{
			if (max_val <= 0.0) return 0.0;
			std::uniform_real_distribution<double> dist(0.0, max_val);
			return dist(rng);
		}

		std::string generate(const std::string& input)
		{
			if (input.find(',') != std::string::npos) {
				std::vector<std::string> items;
				std::stringstream ss(input);
				std::string item;
				while (std::getline(ss, item, ',')) {
					items.push_back(item);
				}
				std::uniform_int_distribution<size_t> dist(0, items.size() - 1);
				return items[dist(rng)];
			}

			if (input == "dice") {
				std::uniform_int_distribution<int> dist(1, 6);
				return std::to_string(dist(rng));
			}
			if (input == "bool") {
				std::uniform_int_distribution<int> dist(0, 1);
				return dist(rng) ? "true" : "false";
			}
			if (input == "color") {
				std::uniform_int_distribution<int> dist(0, 0xFFFFFF);
				return std::format("#{:06X}", dist(rng));
			}

			std::string result;
			const std::string digits = "0123456789";
			const std::string lower = "abcdefghijklmnopqrstuvwxyz";
			const std::string upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
			const std::string hex = "0123456789ABCDEF";

			auto getRandomChar = [&](const std::string& charset) {
				std::uniform_int_distribution<size_t> dist(0, charset.size() - 1);
				return charset[dist(rng)];
				};

			for (char ch : input) {
				switch (ch) {
				case 'd': result += getRandomChar(digits); break;
				case 'a': result += getRandomChar(lower); break;
				case 'A': result += getRandomChar(upper); break;
				case '#': result += getRandomChar(hex); break;
				default:  result += ch; break;
				}
			}
			return result;
		}
	};
}

#include <optional>
#include <format>
#include <istream>
#include <ostream>
#include <memory>
#include <string>

namespace Mawn
{
	/// @brief 離脱シグナル
	struct BreakSignal
	{
		Value value{ false };
	};
	
	/// @brief 回帰シグナル
	struct ContinueSignal
	{
		Value value{ false };
	};

	/// @brief 返却シグナル
	struct ReturnSignal
	{
		Value value{ false };
	};
}

namespace Mawn
{
	/// @brief std::visit 用のオーバーロードヘルパー
	/// @tparam ...Ts 
	template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
	/// @brief std::visit 用のオーバーロードヘルパー
	/// @tparam ...Ts 
	template<class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;
}

//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

#ifndef INCLUDE_NLOHMANN_JSON_FWD_HPP_
#define INCLUDE_NLOHMANN_JSON_FWD_HPP_

#include <cstdint> // int64_t, uint64_t
#include <map> // map
#include <string> // allocator, string
#include <vector> // vector

// #include <nlohmann/detail/abi_macros.hpp>
//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

// This file contains all macro definitions affecting or depending on the ABI

#ifndef JSON_SKIP_LIBRARY_VERSION_CHECK
    #if defined(NLOHMANN_JSON_VERSION_MAJOR) && defined(NLOHMANN_JSON_VERSION_MINOR) && defined(NLOHMANN_JSON_VERSION_PATCH)
        #if NLOHMANN_JSON_VERSION_MAJOR != 3 || NLOHMANN_JSON_VERSION_MINOR != 12 || NLOHMANN_JSON_VERSION_PATCH != 0
            #warning "Already included a different version of the library!"
        #endif
    #endif
#endif

#define NLOHMANN_JSON_VERSION_MAJOR 3   // NOLINT(modernize-macro-to-enum)
#define NLOHMANN_JSON_VERSION_MINOR 12  // NOLINT(modernize-macro-to-enum)
#define NLOHMANN_JSON_VERSION_PATCH 0   // NOLINT(modernize-macro-to-enum)

#ifndef JSON_DIAGNOSTICS
    #define JSON_DIAGNOSTICS 0
#endif

#ifndef JSON_DIAGNOSTIC_POSITIONS
    #define JSON_DIAGNOSTIC_POSITIONS 0
#endif

#ifndef JSON_USE_LEGACY_DISCARDED_VALUE_COMPARISON
    #define JSON_USE_LEGACY_DISCARDED_VALUE_COMPARISON 0
#endif

#ifndef JSON_BRACE_INIT_COPY_SEMANTICS
    #define JSON_BRACE_INIT_COPY_SEMANTICS 0
#endif

#ifndef JSON_PRECISE_STREAM_POSITION
    #define JSON_PRECISE_STREAM_POSITION 0
#endif

#ifndef JSON_STRICT_NUL_HANDLING
    #define JSON_STRICT_NUL_HANDLING 0
#endif

#ifndef JSON_STRICT_BINARY_UTF8
    #define JSON_STRICT_BINARY_UTF8 0
#endif

#ifndef JSON_USE_OBJECTS_FOR_ENUM_KEYED_MAPS
    #define JSON_USE_OBJECTS_FOR_ENUM_KEYED_MAPS 0
#endif

#ifndef JSON_DISABLE_STREAM_BULK_SCAN
    #define JSON_DISABLE_STREAM_BULK_SCAN 0
#endif

#ifndef JSON_DISABLE_UNLOCKED_FILE_IO
    #define JSON_DISABLE_UNLOCKED_FILE_IO 0
#endif

#if JSON_DIAGNOSTICS
    #define NLOHMANN_JSON_ABI_TAG_DIAGNOSTICS _diag
#else
    #define NLOHMANN_JSON_ABI_TAG_DIAGNOSTICS
#endif

#if JSON_DIAGNOSTIC_POSITIONS
    #define NLOHMANN_JSON_ABI_TAG_DIAGNOSTIC_POSITIONS _dp
#else
    #define NLOHMANN_JSON_ABI_TAG_DIAGNOSTIC_POSITIONS
#endif

#if JSON_USE_LEGACY_DISCARDED_VALUE_COMPARISON
    #define NLOHMANN_JSON_ABI_TAG_LEGACY_DISCARDED_VALUE_COMPARISON _ldvcmp
#else
    #define NLOHMANN_JSON_ABI_TAG_LEGACY_DISCARDED_VALUE_COMPARISON
#endif

#if JSON_BRACE_INIT_COPY_SEMANTICS
    #define NLOHMANN_JSON_ABI_TAG_BRACE_INIT_COPY_SEMANTICS _bics
#else
    #define NLOHMANN_JSON_ABI_TAG_BRACE_INIT_COPY_SEMANTICS
#endif

#if JSON_PRECISE_STREAM_POSITION
    #define NLOHMANN_JSON_ABI_TAG_PRECISE_STREAM_POSITION _psp
#else
    #define NLOHMANN_JSON_ABI_TAG_PRECISE_STREAM_POSITION
#endif

#if JSON_STRICT_NUL_HANDLING
    #define NLOHMANN_JSON_ABI_TAG_STRICT_NUL_HANDLING _snul
#else
    #define NLOHMANN_JSON_ABI_TAG_STRICT_NUL_HANDLING
#endif

#if JSON_STRICT_BINARY_UTF8
    #define NLOHMANN_JSON_ABI_TAG_STRICT_BINARY_UTF8 _sbu8
#else
    #define NLOHMANN_JSON_ABI_TAG_STRICT_BINARY_UTF8
#endif

#if JSON_USE_OBJECTS_FOR_ENUM_KEYED_MAPS
    #define NLOHMANN_JSON_ABI_TAG_OBJECTS_FOR_ENUM_KEYED_MAPS _ekmo
#else
    #define NLOHMANN_JSON_ABI_TAG_OBJECTS_FOR_ENUM_KEYED_MAPS
#endif

#if JSON_DISABLE_STREAM_BULK_SCAN
    #define NLOHMANN_JSON_ABI_TAG_DISABLE_STREAM_BULK_SCAN _dsbs
#else
    #define NLOHMANN_JSON_ABI_TAG_DISABLE_STREAM_BULK_SCAN
#endif

#if JSON_DISABLE_UNLOCKED_FILE_IO
    #define NLOHMANN_JSON_ABI_TAG_DISABLE_UNLOCKED_FILE_IO _dufio
#else
    #define NLOHMANN_JSON_ABI_TAG_DISABLE_UNLOCKED_FILE_IO
#endif

#ifdef JSON_NO_SIMD
    #define NLOHMANN_JSON_ABI_TAG_NO_SIMD _ns
#else
    #define NLOHMANN_JSON_ABI_TAG_NO_SIMD
#endif

#ifndef NLOHMANN_JSON_NAMESPACE_NO_VERSION
    #define NLOHMANN_JSON_NAMESPACE_NO_VERSION 0
#endif

// Construct the namespace ABI tags component
#define NLOHMANN_JSON_ABI_TAGS_CONCAT_EX(a, b, c, d, e, f, g, h, i, j, k) json_abi ## a ## b ## c ## d ## e ## f ## g ## h ## i ## j ## k
#define NLOHMANN_JSON_ABI_TAGS_CONCAT(a, b, c, d, e, f, g, h, i, j, k) \
    NLOHMANN_JSON_ABI_TAGS_CONCAT_EX(a, b, c, d, e, f, g, h, i, j, k)

#define NLOHMANN_JSON_ABI_TAGS                                       \
    NLOHMANN_JSON_ABI_TAGS_CONCAT(                                   \
            NLOHMANN_JSON_ABI_TAG_DIAGNOSTICS,                       \
            NLOHMANN_JSON_ABI_TAG_LEGACY_DISCARDED_VALUE_COMPARISON, \
            NLOHMANN_JSON_ABI_TAG_DIAGNOSTIC_POSITIONS,              \
            NLOHMANN_JSON_ABI_TAG_BRACE_INIT_COPY_SEMANTICS,         \
            NLOHMANN_JSON_ABI_TAG_PRECISE_STREAM_POSITION,           \
            NLOHMANN_JSON_ABI_TAG_STRICT_NUL_HANDLING,               \
            NLOHMANN_JSON_ABI_TAG_STRICT_BINARY_UTF8,                \
            NLOHMANN_JSON_ABI_TAG_OBJECTS_FOR_ENUM_KEYED_MAPS,       \
            NLOHMANN_JSON_ABI_TAG_DISABLE_STREAM_BULK_SCAN,          \
            NLOHMANN_JSON_ABI_TAG_DISABLE_UNLOCKED_FILE_IO,          \
            NLOHMANN_JSON_ABI_TAG_NO_SIMD)

// Construct the namespace version component
#define NLOHMANN_JSON_NAMESPACE_VERSION_CONCAT_EX(major, minor, patch) \
    _v ## major ## _ ## minor ## _ ## patch
#define NLOHMANN_JSON_NAMESPACE_VERSION_CONCAT(major, minor, patch) \
    NLOHMANN_JSON_NAMESPACE_VERSION_CONCAT_EX(major, minor, patch)

#if NLOHMANN_JSON_NAMESPACE_NO_VERSION
#define NLOHMANN_JSON_NAMESPACE_VERSION
#else
#define NLOHMANN_JSON_NAMESPACE_VERSION                                 \
    NLOHMANN_JSON_NAMESPACE_VERSION_CONCAT(NLOHMANN_JSON_VERSION_MAJOR, \
                                           NLOHMANN_JSON_VERSION_MINOR, \
                                           NLOHMANN_JSON_VERSION_PATCH)
#endif

// Combine namespace components
#define NLOHMANN_JSON_NAMESPACE_CONCAT_EX(a, b) a ## b
#define NLOHMANN_JSON_NAMESPACE_CONCAT(a, b) \
    NLOHMANN_JSON_NAMESPACE_CONCAT_EX(a, b)

#ifndef NLOHMANN_JSON_NAMESPACE
#define NLOHMANN_JSON_NAMESPACE               \
    nlohmann::NLOHMANN_JSON_NAMESPACE_CONCAT( \
            NLOHMANN_JSON_ABI_TAGS,           \
            NLOHMANN_JSON_NAMESPACE_VERSION)
#endif

#ifndef NLOHMANN_JSON_NAMESPACE_BEGIN
#define NLOHMANN_JSON_NAMESPACE_BEGIN                \
    namespace nlohmann                               \
    {                                                \
    inline namespace NLOHMANN_JSON_NAMESPACE_CONCAT( \
                NLOHMANN_JSON_ABI_TAGS,              \
                NLOHMANN_JSON_NAMESPACE_VERSION)     \
    {
#endif

#ifndef NLOHMANN_JSON_NAMESPACE_END
#define NLOHMANN_JSON_NAMESPACE_END                                     \
    }  /* namespace (inline namespace) NOLINT(readability/namespace) */ \
    }  // namespace nlohmann
#endif

/*!
@brief namespace for Niels Lohmann
@see https://github.com/nlohmann
@since version 1.0.0
*/
NLOHMANN_JSON_NAMESPACE_BEGIN

/*!
@brief default JSONSerializer template argument

This serializer ignores the template arguments and uses ADL
([argument-dependent lookup](https://en.cppreference.com/w/cpp/language/adl))
for serialization.
*/
template<typename T = void, typename SFINAE = void>
struct adl_serializer; // IWYU pragma: keep

/// a class to store JSON values
/// @sa https://json.nlohmann.me/api/basic_json/
template<template<typename U, typename V, typename... Args> class ObjectType =
         std::map,
         template<typename U, typename... Args> class ArrayType = std::vector,
         class StringType = std::string, class BooleanType = bool,
         class NumberIntegerType = std::int64_t,
         class NumberUnsignedType = std::uint64_t,
         class NumberFloatType = double,
         template<typename U> class AllocatorType = std::allocator,
         template<typename T, typename SFINAE = void> class JSONSerializer =
         adl_serializer,
         class BinaryType = std::vector<std::uint8_t>, // cppcheck-suppress syntaxError
         class CustomBaseClass = void>
class basic_json; // IWYU pragma: keep

/// @brief JSON Pointer defines a string syntax for identifying a specific value within a JSON document
/// @sa https://json.nlohmann.me/api/json_pointer/
template<typename RefStringType>
class json_pointer; // IWYU pragma: keep

/*!
@brief default specialization
@sa https://json.nlohmann.me/api/json/
*/
using json = basic_json<>;

/// @brief a minimal map-like container that preserves insertion order
/// @sa https://json.nlohmann.me/api/ordered_map/
template<class Key, class T, class IgnoredLess, class Allocator>
struct ordered_map; // IWYU pragma: keep

/// @brief specialization that maintains the insertion order of object keys
/// @sa https://json.nlohmann.me/api/ordered_json/
using ordered_json = basic_json<nlohmann::ordered_map>;

NLOHMANN_JSON_NAMESPACE_END

#endif  // INCLUDE_NLOHMANN_JSON_FWD_HPP_

namespace Mawn
{
	using json = nlohmann::json;
}

namespace Mawn
{
	// Ptr 識別用のビット定数 (MSB: 最上位ビット)
	constexpr Ptr OBJECT_PTR_BIT = 1ULL << 63;

	/// @brief オブジェクトの内部構造
	struct ObjectInstance
	{
		std::unordered_map<std::string, Value> fields;  //< フィールド名

		// ---- /import で読み込んだライブラリのときだけ使う(普通のオブジェクトは空) ----
		std::shared_ptr<const LamdaAST> libraryHeader{};  ///< ライブラリのヘッダ(説明文とメタ情報の仮引数)
		std::string libraryPath{};                        ///< /import に渡されたファイル名
		std::vector<std::string> libraryExports{};        ///< ライブラリが公開している名前
	};

	/// @brief AST評価クラスのインタフェース
	class IEvaluator
	{
	public:
		/// @brief コンストラクタ
		IEvaluator() = default;
		/// @brief デストラクタ
		virtual ~IEvaluator() = default;

		/// @brief ノードを評価する
		/// @param node ノード
		/// @return 値
		virtual Value Evaluate(const ASTNode& node) = 0;
		/// @brief 値を評価する
		/// @param _value 値
		/// @return 値
		virtual Value Evaluate(const Value& _value) = 0;

		/// @brief 出力ストリーム
		/// @return 出力ストリーム
		virtual std::ostream& OS() = 0;
		/// @brief 出力ストリームを設定する
		/// @param _os 設定する出力ストリーム
		virtual void OS(std::ostream& _os) = 0;
		/// @brief 入力ストリーム
		/// @return 入力ストリーム
		virtual std::istream& IS() = 0;
		/// @brief 入力ストリームを設定する
		/// @param _os 設定する入力ストリーム
		virtual void IS(std::istream& _is) = 0;
		/// @brief コマンド
		/// @return コマンド
		virtual Command& RefCommand() = 0;

		virtual std::pair<std::shared_ptr<ObjectInstance>, std::string> ResolveObjectField(const std::string& fullPath) = 0;
		virtual std::string ResolveTargetVariableName(const ASTNode& targetNode) = 0;

		virtual std::string& LastVariable() = 0;
		virtual std::unordered_map<std::string, Value>& Variables() = 0;
		virtual std::unordered_map<std::string, Value>& GlobalMemory() = 0;
		virtual std::vector<std::shared_ptr<ASTNode>>& Lamdas() = 0;
		virtual std::vector<std::shared_ptr<ObjectInstance>>& Objects() = 0;
		virtual std::unordered_map<const ASTNode*, size_t>& LamdaAddressToId() = 0;
		virtual AST::SmartRand& SmartRand() = 0;
		virtual std::string ToJson(const Value& val) = 0;
		/// @brief このコマンド呼び出しの結果が、代入の右辺として直接使われているか
		virtual bool IsAssignedResult(const CallCmdAST& _node) const = 0;
		virtual Ptr RegisterLamda(const std::shared_ptr<ASTNode>& _lamdaNode) = 0;

		/// @brief Valueから暗黙的に文字列を取り出す
		/// @param val 
		/// @return 
		static std::string ToString(const Value& val)
		{
			return std::visit(Overloaded
				{
					[](double d) -> std::string { return FormatCleanDouble(d); },
					[](bool b) -> std::string { return (b ? "true" : "false"); },
					[](std::string s) -> std::string { return s; },
					[](Ptr p) -> std::string
					{
						if (IsObjectPtr(p))
						{
							return std::format("[ObjectPtr: {}]", GetRawIndex(p));
						}
						else
						{
							return std::format("[LamdaPtr: {}]",GetRawIndex(p));
						}
					}
				}, val);
		}

		// Value から暗黙的に double を取り出す（文字列なら数値へ変換）
		static std::optional<double> ToDouble(const Value& val)
		{
			return std::visit(Overloaded
				{
					[](double d) -> std::optional<double> { return d; },
					[](bool b) -> std::optional<double> { return b ? 1.0 : 0.0; },
					[](const std::string& s) -> std::optional<double> {
						try
						{
							size_t pos = 0;
							double d = std::stod(s, &pos);
							return d;
						}
						catch (...) {
							return std::nullopt; // 数値変換失敗
						}
					},
					[](Ptr) -> std::optional<double> { return std::nullopt; }
				}, val);
		}

		static size_t CountUtf8CodePoints(const std::string& str)
		{
			size_t count = 0;
			for (unsigned char c : str)
			{
				if ((c & 0xC0) != 0x80)
				{
					count++;
				}
			}
			return count;
		}

		static std::string FormatCleanDouble(double val)
		{
			return std::format("{:.15g}", val);
		}

		static bool IsObjectPtr(Ptr ptr) { return (ptr & OBJECT_PTR_BIT) != 0; }
		static bool IsLamdaPtr(Ptr ptr) { return (ptr & OBJECT_PTR_BIT) == 0; }
		static size_t GetRawIndex(Ptr ptr) { return static_cast<size_t>(ptr & ~OBJECT_PTR_BIT); }
	};
}

namespace Mawn
{
	class ASTCommandEvaluater
	{
	public:
		explicit ASTCommandEvaluater(Command& _command) :
			command{ _command }
		{}

		~ASTCommandEvaluater() = default;

		Value Evaluate(const CallCmdAST& _node, IEvaluator& _evaluator)
		{
			auto itr = command.table.find(_node.callee);
			if (itr == command.table.end())
			{
				throw ErrorRuntime{ std::format("コマンド「{}」は存在しないため実行できません。", _node.callee) };
			}

			if (itr->second.keyword != "/if")
			{
				const size_t REQUIRE_ARGS_COUNT = itr->second.steps.size() - 1;
				if (_node.args.size() > REQUIRE_ARGS_COUNT)
				{
					throw ErrorRuntime{ std::format("コマンド「{}」に渡される引数が多すぎます。正しくは{}個なのに{}個ある。", _node.callee, REQUIRE_ARGS_COUNT, _node.args.size()) };
				}
				if (_node.args.size() < REQUIRE_ARGS_COUNT)
				{
					throw ErrorRuntime{ std::format("コマンド「{}」に渡される引数が足りません。正しくは{}個なのに{}個ある。", _node.callee, REQUIRE_ARGS_COUNT, _node.args.size()) };
				}
				
				_evaluator.GlobalMemory()["ArgCount"] = REQUIRE_ARGS_COUNT;
				for (size_t i = 0; i < REQUIRE_ARGS_COUNT; i++)
				{
					//_evaluator.GlobalMemory()[std::format("Arg-{}", i)] = _evaluator.Evaluate(_node.args[i]);
				}
			}

			return itr->second.onCalled(_node, _evaluator, command.config);
		}

	private:
		Command& command;
	};
}

namespace Mawn
{
	class ASTEvaluator : public IEvaluator
	{
		/// @brief 呼び出し中だけ this を差し替え、スコープを抜けたら(例外でも)元に戻す
		class ThisScope
		{
		public:
			ThisScope(std::unordered_map<std::string, Value>& _vars, const Value& _newThis) :
				vars{ _vars }
			{
				auto it = vars.find("this");
				if (it != vars.end())
				{
					old = it->second;   // 元の this を退避(なければ nullopt のまま)
				}
				vars["this"] = _newThis;
			}

			~ThisScope()
			{
				if (old.has_value())
				{
					vars["this"] = *old;
				}
				else
				{
					vars.erase("this");   // 元々なかったなら消す
				}
			}

			ThisScope(const ThisScope&) = delete;
			ThisScope& operator=(const ThisScope&) = delete;

		private:
			std::unordered_map<std::string, Value>& vars;
			std::optional<Value> old{};
		};
		class CallDepthScope
		{
		public:
			static constexpr size_t kMaxCallDepth = 400;   ///< ラムダ呼び出しの入れ子の上限

			explicit CallDepthScope(size_t& _depth) : depth{ _depth }
			{
				if (depth >= kMaxCallDepth)
				{
					throw ErrorRuntime{ std::format(
						"ラムダ式の呼び出しが深すぎます(上限 {} 段)。再帰が止まらなくなっていないか確認してください。",
						kMaxCallDepth) };
				}
				++depth;
			}
			~CallDepthScope() { --depth; }

			CallDepthScope(const CallDepthScope&) = delete;
			CallDepthScope& operator=(const CallDepthScope&) = delete;

		private:
			size_t& depth;
		};
		class AssignedCmdScope
		{
		public:
			AssignedCmdScope(const CallCmdAST*& _slot, const CallCmdAST* _cmd) :
				slot{ _slot }, old{ _slot }
			{
				slot = _cmd;
			}
			~AssignedCmdScope() { slot = old; }

			AssignedCmdScope(const AssignedCmdScope&) = delete;
			AssignedCmdScope& operator=(const AssignedCmdScope&) = delete;

		private:
			const CallCmdAST*& slot;
			const CallCmdAST* old;
		};
	public:
		/// @brief コンストラクタ
		/// @param _ostream 出力ストリーム
		/// @param _istream 入力ストリーム
		ASTEvaluator(
			std::ostream& _ostream,
			std::istream& _istream,
			Command& _command) :
			pOstream_{ &_ostream },
			pIstream_{ &_istream },
			command{ _command }
		{}

		/// @brief デストラクタ
		~ASTEvaluator() = default;

	private:
		bool IsAssignedResult(const CallCmdAST& _node) const override { return assignedCmd == &_node; }

		std::ostream& OS() override { return *pOstream_; }
		void OS(std::ostream& _os) override { pOstream_ = &_os; }
		std::istream& IS() override { return *pIstream_; }
		void IS(std::istream& _is) override { pIstream_ = &_is; }
		Command& RefCommand() override { return command; }

		Value Evaluate(const ASTNode& node) override
		{
			return std::visit([this](auto&& n) -> Value
				{
					return this->Eval(n);
				}, node);
		}

		Value Evaluate(const Value& _value) override
		{
			return std::visit([this](auto&& v) -> Value
				{
					return this->EvalV(v);
				}, _value);
		}

		void WriteToJson(json& _json, const std::string_view _key, const Value& _val)
		{
			return std::visit(Overloaded
				{
					[&](double d) -> void { _json[_key] = d; },
					[&](bool b) -> void { _json[_key] = b; },
					[&](std::string s) -> void { _json[_key] = s; },
					[&](Ptr p) -> void
					{
						if (!IsObjectPtr(p))
						{
							return;  // オブジェクトではないなら無視
						}

						const auto& pObject = Objects()[GetRawIndex(p)];
						if (!pObject)
						{
							return;
						}

						json j = {};
						for (const auto& [field, v] : pObject->fields)
						{
							WriteToJson(j, field, v);
						}

						_json[_key] = j;
					}
				}, _val);
		}

		std::string ToJson(const Value& val) override
		{
			return std::visit(Overloaded
				{
					[this](Ptr p) -> std::string
					{
						if (IsObjectPtr(p))
						{
							const auto& pObject = Objects()[GetRawIndex(p)];
							if (!pObject)
							{
								return "";
							}
							json j = {};
							for (const auto& [field, value] : pObject->fields)
							{
								WriteToJson(j, field, value);
							}
							return j.dump();
						}
						else
						{
							return ToString(p);
						}
					},
					[](auto&& v) -> std::string { return ToString(v); },
				}, val);
		}

		std::pair<std::shared_ptr<ObjectInstance>, std::string> ResolveObjectField(const std::string& fullPath)
		{
			size_t dotPos = fullPath.find('.');
			if (dotPos == std::string::npos)
			{
				return { nullptr, fullPath };
			}

			std::string objVarName = fullPath.substr(0, dotPos);
			std::string fieldName = fullPath.substr(dotPos + 1);

			auto it = variables.find(objVarName);
			if (it == variables.end())
			{
				throw ErrorRuntime{ std::format("オブジェクト '{}' が存在しません。", objVarName) };
			}

			auto pPtr = std::get_if<Ptr>(&it->second);
			if (!pPtr || !IsObjectPtr(*pPtr))
			{
				throw ErrorRuntime{ std::format("'{}' はオブジェクトではありません。", objVarName) };
			}

			size_t objIdx = GetRawIndex(*pPtr);
			if (objIdx >= objects.size())
			{
				throw ErrorRuntime{ "無効なオブジェクトポインタです。" };
			}

			return { objects[objIdx], fieldName };
		}

		std::string ResolveTargetVariableName(const ASTNode& targetNode)
		{
			if (auto var = std::get_if<VariableAST>(&targetNode))
			{
				
				return var->name;
			}
			else if (auto callLocal = std::get_if<CallLocalAST>(&targetNode))
			{
				Value evaluated = Evaluate(*callLocal->expr.get());

				if (auto pStr = std::get_if<std::string>(&evaluated))
				{
					auto it = variables.find(*pStr);
					if (it != variables.end())
					{
						if (auto pInnerStr = std::get_if<std::string>(&it->second))
						{
							return *pInnerStr;
						}
					}
					return *pStr;
				}
				else if (std::get_if<Ptr>(&evaluated))
				{
					throw ErrorRuntime{ "関数ポインタへの直接代入はできません。" };
				}
			}
			else if (auto makeLocal = std::get_if<MakeLocalAST>(&targetNode))
			{
				Value evaluated = Evaluate(*makeLocal->expr.get());

				if (auto pStr = std::get_if<std::string>(&evaluated))
				{
					return *pStr;
				}
				else if (std::get_if<Ptr>(&evaluated))
				{
					throw ErrorRuntime{ "関数ポインタへの直接代入はできません。" };
				}
			}

			throw ErrorRuntime{ "代入対象を解析できません。" };
		}

		/// @brief 数値リテラルを評価する
		/// @param node 数値リテラルのノード
		/// @return 値
		Value Eval(const NumberLiteralAST& node) { return node.value; }
		/// @brief 文字列リテラルを評価する
		/// @param node 文字列リテラルのノード
		/// @return 値
		Value Eval(const StringLiteralAST& node) { return node.value; }
		/// @brief 真偽値リテラルを評価する
		/// @param node 真偽値リテラル
		/// @return 値
		Value Eval(const BooleanLiteralAST& node) { return node.value; }

		/// @brief `x = _` の x を未宣言状態に戻す
		Value EraseAssignTarget(const AssignAST& node)
		{
			std::string targetName;
			if (node.target)
			{
				targetName = ResolveTargetVariableName(*node.target);
			}
			else
			{
				if (lastVariable.empty())
				{
					throw ErrorRuntime{ "暗黙的対象の削除には変数が必要です。" };
				}
				targetName = lastVariable;
			}

			if (targetName.find('.') != std::string::npos)
			{
				auto [obj, fieldName] = ResolveObjectField(targetName);
				if (obj)
				{
					obj->fields.erase(fieldName);   // 無ければ何も起きない
				}
			}
			else
			{
				variables.erase(targetName);
			}
			return 0.0;
		}

		/// @brief 変数を評価する
		/// @param node 変数ノード
		/// @return 値
		Value Eval(const VariableAST& node)
		{
			// オブジェクト内参照 ( A.B ) のような形式なら
			if (node.name.find('.') != std::string::npos)
			{
				auto [obj, fieldName] = ResolveObjectField(node.name);
				if (obj)
				{
					auto it = obj->fields.find(fieldName);
					if (it != obj->fields.end())
					{
						return it->second;
					}
				}
				throw ErrorRuntime{ std::format("オブジェクト '{}' は宣言されていません。", node.name) };
			}

			if (variables.find(node.name) != variables.end())
			{
				return variables[node.name];
			}

			throw ErrorRuntime{ std::format("変数 '{}' は宣言されていません。", node.name) };
		}

		Value Eval(const AssignAST& node)
		{
			// 右辺が `_` なら代入ではなく「削除」
			if (const auto* pVar = std::get_if<VariableAST>(node.value.get());
				pVar && pVar->name == "_")
			{
				return EraseAssignTarget(node);
			}

			Value val{};
			{
				// 右辺が直接コマンド呼び出しなら、そのコマンドに「代入される」ことを伝える
				AssignedCmdScope scope{ assignedCmd, std::get_if<CallCmdAST>(node.value.get()) };
				val = Evaluate(*node.value);
			}

			if (node.target)
			{
				std::string targetVarName = ResolveTargetVariableName(*node.target.get());

				if (targetVarName.find('.') != std::string::npos)
				{
					auto [obj, fieldName] = ResolveObjectField(targetVarName);
					if (obj)
					{
						obj->fields[fieldName] = val;
						return val;
					}
				}

				variables[targetVarName] = val;
			}
			else
			{
				if (lastVariable.empty())
				{
					throw ErrorRuntime{ "暗黙的対象代入には変数が必要です。" };
				}
				variables[lastVariable] = val;
			}
			return val;
		}

		/// @brief オブジェクトリテラルノードを評価する
		/// @param node オブジェクトノード
		/// @return 値
		Value Eval(const DictLiteralAST& node)
		{
			auto obj = std::make_shared<ObjectInstance>();
			std::optional<Ptr> ctorPtr{};   // "@" : コンストラクタ

			for (const auto& [key, exprNode] : node.entries)
			{
				// "@" と "~" はラムダ式でなければエラー(書き間違いを黙って通さない)
				const bool isLifecycleKey = (key == "@" || key == "~");
				if (isLifecycleKey && !std::holds_alternative<LamdaAST>(*exprNode.get()))
				{
					throw ErrorRuntime{ std::format("'{}' にはラムダ式を書いてください。", key) };
				}

				if (std::holds_alternative<LamdaAST>(*exprNode.get()))
				{
					const Ptr lamda = RegisterLamda(exprNode);
					obj->fields[key] = lamda;
					if (key == "@")
					{
						ctorPtr = lamda;
					}
				}
				else  // ラムダ式ではないならそのまま評価する
				{
					obj->fields[key] = Evaluate(*exprNode);
				}
			}

			Ptr rawIndex = objects.size();
			objects.push_back(obj);
			const Ptr objPtr = rawIndex | OBJECT_PTR_BIT;

			// 全フィールドが揃ってから、this をこのオブジェクトにしてコンストラクタを呼ぶ
			if (ctorPtr)
			{
				ThisScope scope{ variables, Value{ objPtr } };
				Evaluate(Value{ *ctorPtr });
			}

			return objPtr;
		}

		Ptr RegisterLamda(const std::shared_ptr<ASTNode>& _lamdaNode) override
		{
			if (!_lamdaNode)
			{
				throw ErrorRuntime{ "空のラムダノードは登録できません。" };
			}

			const auto* pLamdaAST = std::get_if<LamdaAST>(_lamdaNode.get());
			if (!pLamdaAST)
			{
				throw ErrorRuntime{ "LamdaAST ではないノードをラムダとして登録しようとしました。" };
			}

			// すでに登録済みなら既存の Ptr を返す（重複登録を防ぐ）
			if (pLamdaAST->expr)
			{
				if (auto it = lamdaAddressToId.find(pLamdaAST->expr.get()); it != lamdaAddressToId.end())
				{
					return it->second;
				}
			}

			const Ptr rawIndex = static_cast<Ptr>(lamdas.size());
			lamdas.push_back(_lamdaNode);

			if (pLamdaAST->expr)
			{
				lamdaAddressToId[pLamdaAST->expr.get()] = rawIndex;
			}

			return rawIndex;
		}

		void PreScan(const std::vector<ASTNode>& statements)
		{
			for (const auto& stmt : statements)
			{
				if (auto assign = std::get_if<AssignAST>(&stmt))
				{
					if (auto var = std::get_if<VariableAST>(assign->target.get()))
					{
						if (std::holds_alternative<LamdaAST>(*assign->value.get()))
						{
							variables[var->name] = RegisterLamda(assign->value);
						}
					}
				}
			}
		}

		Value Eval(const BlockAST& node)
		{
			PreScan(node.statements);

			Value lastVal = 0.0;
			for (const auto& stmt : node.statements)
			{
				lastVal = Evaluate(stmt);
			}
			return lastVal;
		}

		Value Eval(const ProgramAST& node)
		{
			PreScan(node.statements);

			Value lastVal = 0.0;
			for (const auto& stmt : node.statements)
			{
				try
				{
					lastVal = Evaluate(stmt);
				}
				catch (const ReturnSignal& _signal)
				{
					lastVal = _signal.value;
					break;
				}
				catch (const BreakSignal&)
				{
					throw ErrorRuntime{ "'/break' で中断するループが見つかりません。" };
				}
				catch (const ContinueSignal& _signal)
				{
					lastVal = _signal.value;
					continue;
				}
			}
			return lastVal;
		}

		/// @brief コマンドを評価する
		/// @param node コマンドノード
		/// @return 値
		Value Eval(const CallCmdAST& node)
		{
			ASTCommandEvaluater astCommandEvaluater = command.ASTEvaluater();

			return astCommandEvaluater.Evaluate(node, *this);
		}

		Value Eval(const MakeLocalAST& _node)
		{
			Value current = Evaluate(*_node.expr.get());

			if (auto pStr = std::get_if<std::string>(&current))
			{
				if (pStr->find('.') != std::string::npos)
				{
					auto [obj, fieldName] = ResolveObjectField(*pStr);
					if (obj)
					{
						auto fit = obj->fields.find(fieldName);
						if (fit != obj->fields.end()) return fit->second;
						return 0.0;
					}
				}

				auto it = variables.find(*pStr);
				if (it != variables.end())
				{
					return it->second;
				}

				variables[*pStr] = 0.0;
				return 0.0;
			}

			return current;
		}

		// ★ 修正: メソッド呼び出し時の `this` バインドおよび `this.x` の解決を正しく行う
		Value Eval(const CallLocalAST& _node)
		{
			// 式が VariableAST の場合、直接名前を取得してオブジェクトフィールド判定を行う
			std::string rawVarName;
			if (auto pVar = std::get_if<VariableAST>(_node.expr.get()))
			{
				rawVarName = pVar->name;
			}

			if (!rawVarName.empty() && rawVarName.find('.') != std::string::npos)
			{
				auto [obj, fieldName] = ResolveObjectField(rawVarName);
				if (obj)
				{
					auto fit = obj->fields.find(fieldName);
					if (fit != obj->fields.end())
					{
						std::string objVarName = rawVarName.substr(0, rawVarName.find('.'));
						ThisScope scope{ variables, variables[objVarName] };
						return Evaluate(fit->second);
					}
				}
			}

			Value current = Evaluate(*_node.expr.get());

			while (auto pStr = std::get_if<std::string>(&current))
			{
				if (pStr->find('.') != std::string::npos)
				{
					auto [obj, fieldName] = ResolveObjectField(*pStr);
					if (obj)
					{
						auto fit = obj->fields.find(fieldName);
						if (fit != obj->fields.end())
						{
							std::string objVarName = pStr->substr(0, pStr->find('.'));
							ThisScope scope{ variables, variables[objVarName] };
							return Evaluate(fit->second);
						}
					}
				}

				auto it = variables.find(*pStr);
				if (it != variables.end())
				{
					current = it->second;
				}
				else
				{
					auto fallbackIt = variables.find("_");
					if (fallbackIt != variables.end())
					{
						current = fallbackIt->second;
					}
					else
					{
						throw ErrorRuntime{ "指定された関数または変数 '" + *pStr + "' が見つかりません。" };
					}
					break;
				}
			}

			return std::visit(Overloaded
				{
					[this](Ptr _ptr) -> Value
			{
				if (IsLamdaPtr(_ptr))
				{
					return Evaluate(_ptr);
				}
				else
				{
					return _ptr;
				}
			},
				[](auto&& _val) -> Value
			{
				return _val;
			}
				}, current);
		}

		Value Eval(const ClauseAST&) { return 0.0; }
		Value Eval(const LamdaAST& _node)
		{
			// 未登録なら登録して Ptr を返す(operator[] だと 0 が作られてしまう)
			if (_node.expr)
			{
				if (auto it = lamdaAddressToId.find(_node.expr.get()); it != lamdaAddressToId.end())
				{
					return static_cast<Ptr>(it->second);
				}
			}
			return RegisterLamda(std::make_shared<ASTNode>(_node));
		}

		double EvalV(const double& _value) { return _value; }
		const std::string EvalV(const std::string& _value) { return _value; }
		bool EvalV(const bool& _value) { return _value; }

		/// @brief 仮引数の検査。設定済みならそのまま使い(消さない)、未設定なら既定値、無ければエラー
		void BindLamdaParams(const LamdaAST& lamda)
		{
			for (const auto& param : lamda.params)
			{
				if (variables.find(param.name) != variables.end())
				{
					continue;
				}

				if (param.defaultValue)
				{
					variables[param.name] = Evaluate(*param.defaultValue);
					continue;
				}

				throw ErrorRuntime{ std::format(
					"引数 '{}'({}) が設定されていません。呼び出す前に {} = ... で値を入れてください。",
					param.name, param.doc, param.name) };
			}
		}
		Value EvalV(const Ptr& _value)
		{
			if (IsLamdaPtr(_value))
			{
				size_t idx = GetRawIndex(_value);
				if (idx >= lamdas.size())
				{
					throw ErrorRuntime{ "無効なラムダポインタ呼び出し" };
				}

				if (const auto* pLamdaAST = std::get_if<LamdaAST>(&*lamdas[idx].get()))
				{
					if (!pLamdaAST->expr)
					{
						return 0.0; // 空のラムダは何もしない
					}
					CallDepthScope depthScope{ callDepth };
					BindLamdaParams(*pLamdaAST);
					Mawn::Value lastV{};
					try
					{
						lastV = Evaluate(*pLamdaAST->expr.get());
					}
					catch (ReturnSignal& _signal)
					{
						lastV = _signal.value;
					}
					return lastV;
				}
			}
			else if (IsObjectPtr(_value))
			{
				size_t idx = GetRawIndex(_value);
				if (idx >= objects.size())
				{
					throw ErrorRuntime{ "無効なオブジェクトポインタ呼び出し" };
				}
				return _value;
			}

			return 0.0;
		}
		Value Eval(const Eof&) { return 0.0; }

		std::string& LastVariable() override { return lastVariable; }
		std::unordered_map<std::string, Value>& Variables() override { return variables; }
		std::unordered_map<std::string, Value>& GlobalMemory() override { return globalMemory; }
		std::vector<std::shared_ptr<ASTNode>>& Lamdas() override { return lamdas; }
		std::vector<std::shared_ptr<ObjectInstance>>& Objects() override { return objects; }
		std::unordered_map<const ASTNode*, size_t>& LamdaAddressToId() override { return lamdaAddressToId; }
		AST::SmartRand& SmartRand() override { return smartRand; }

	private:
		std::string lastVariable;                                     ///< 最後に参照した変数名
		size_t callDepth{ 0 };   ///< 現在のラムダ呼び出しの深さ
		std::unordered_map<std::string, Value> variables;             ///< 変数
		std::unordered_map<std::string, Value> globalMemory;          ///< メモリ
		std::vector<std::shared_ptr<ASTNode>> lamdas;                 ///< ラムダ式
		std::vector<std::shared_ptr<ObjectInstance>> objects;         ///< オブジェクト
		std::unordered_map<const ASTNode*, size_t> lamdaAddressToId;  ///< ラムダ式ポインタをIdに変換
		AST::SmartRand smartRand{};                                   ///< 乱数
		const CallCmdAST* assignedCmd{ nullptr };   ///< 代入の右辺として評価中のコマンド
		std::ostream* pOstream_;
		std::istream* pIstream_;
		Command& command;
	};
}

namespace Mawn
{
	namespace fs = std::filesystem;
	
	/// @brief もんスクリプト
	class MawnScript
	{
	private:
		MawnScript() = delete;
		~MawnScript() = delete;
	
	public:
		/// @brief 言語バージョンを取得する
		/// @return 言語バージョン
		inline static std::string_view Version() { return MAWN_VERSION; }

		/// @brief ファイルから実行
		/// @param _fileName ソースファイル
		/// @param _config 設定
		/// @return 問題なく実行できたか true / false
		inline static bool ExecuteFromFile(const fs::path& _fileName, const Config& _config)
		{
			if (!fs::is_regular_file(_fileName))
			{
				_config.osDebug << std::format("指定のファイルが存在しません: {}", _fileName.string()) << std::endl;
				return false;
			}

			std::ifstream ifs{ _fileName };

			if (!ifs || !ifs.is_open())
			{
				_config.osDebug << std::format("ファイルを開けませんでした: {}", _fileName.string()) << std::endl;
				return false;
			}

			std::string content(
				(std::istreambuf_iterator<char>(ifs)),
				std::istreambuf_iterator<char>());

			ifs.close();

			return Execute(content, _config);
		}

		/// @brief 実行
		/// @param _source ソース
		/// @param _config 設定
		/// @return 問題なく実行できたか true / false
		inline static bool Execute(std::string_view _source, const Config& _config)
		{
			Tokenizer tokenizer{ _source };

			const CommandTable overloadedCommandTable = ConvertToCommandTable(_config.commandBundles);

			std::vector<Token> tokens = tokenizer.Tokenize();

			// デバッグモードで分解したトークン一覧を表示
			if (_config.useDebug)
			{
				_config.osDebug << "=== トークン一覧 ===" << std::endl;
				for (const auto& [type, value, line, count] : tokens)
				{
					_config.osDebug << "(行:" << line << ", 文字:" << count << ")" << ": " << value << std::endl;
				}
				_config.osDebug << std::endl;
			}

			try
			{
				_config.osDebug << "=== コマンド読み込み ===" << std::endl;
				_config.osDebug << std::format("{}個のコマンドを追加", _config.commandBundles.size()) << std::endl;
				CommandTable table = ConvertToCommandTable(_config.commandBundles);

				Command command = Command::Make({ table }, _config);
				_config.osDebug << std::endl;
				
				SyntaxParser syntaxParser{ tokens, command };
				ASTNode rootNode = syntaxParser.Parsing();

				// -debug 指定時のみ AST 構文木を表示
				if (_config.useDebug)
				{
					_config.osDebug << "=== AST 構文木 ===" << std::endl;
					std::visit(ASTPrinter{ _config.osDebug }, rootNode);
					_config.osDebug << "実行中" << std::endl;
				}

				if (_config.isReadonly)
				{
					return true;  // 解析だけして終了
				}

				ASTEvaluator astEvaluator{ _config.os, _config.is, command };
				IEvaluator& evaluator{ astEvaluator };

				Value lastV{};

				try
				{
					lastV = evaluator.Evaluate(rootNode);
				}
				catch (const std::exception&)
				{
					if (_config.isDumpOnRuntimeError)
					{
						_config.osDebug << "実行時エラーダンプ" << std::endl;

						_config.osDebug << "---LastVariable---" << std::endl;
						if (evaluator.LastVariable().empty())
						{
							_config.osDebug << "情報なし" << std::endl;
						}
						else
						{
							_config.osDebug << evaluator.LastVariable() << ":" << evaluator.ToString(evaluator.Variables()[evaluator.LastVariable()]) << std::endl;
						}
						_config.osDebug << std::endl;

						_config.osDebug << "---Variables---" << std::endl;
						_config.osDebug << "個数: " << evaluator.Variables().size() << std::endl;
						for (const auto& [name, v] : evaluator.Variables())
						{
							_config.osDebug << name << ":" << evaluator.ToString(v) << std::endl;
						}
						_config.osDebug << std::endl;

						_config.osDebug << "---GlobalMemory---" << std::endl;
						_config.osDebug << "個数: " << evaluator.GlobalMemory().size() << std::endl;
						for (const auto& [name, v] : evaluator.GlobalMemory())
						{
							_config.osDebug << name << ":" << evaluator.ToString(v) << std::endl;
						}
						_config.osDebug << std::endl;
						
						_config.osDebug << "---Lamdas---" << std::endl;
						_config.osDebug << "個数: " << evaluator.Lamdas().size() << std::endl;
						_config.osDebug << std::endl;

						_config.osDebug << "---Objects---" << std::endl;
						_config.osDebug << "個数: " << evaluator.Objects().size() << std::endl;
						_config.osDebug << std::endl;

						_config.osDebug << "---LamdaAddressToId---" << std::endl;
						_config.osDebug << "個数: " << evaluator.LamdaAddressToId().size() << std::endl;
						_config.osDebug << std::endl;
						
						_config.osDebug << "---SmartRand---" << std::endl;
						_config.osDebug << "情報なし" << std::endl;
						_config.osDebug << std::endl;
					}
					throw;
				}

				if (_config.isHideFinishValue)
				{
					return true;  // 終了値は表示せずに終了
				}

				std::visit([&_config](auto&& v)
					{
						_config.os << "終了値:" << v << std::endl;
					}, lastV);
			}
			catch (const ErrorSyntax& e)
			{
				_config.osDebug << std::format("構文解析エラー (行 {} 文字 {}): {}", e.line, e.count, e.what()) << std::endl;
				return false;
			}
			catch (const ErrorRuntime& e)
			{
				_config.osDebug << std::format("ランタイムエラー: {}", e.what()) << std::endl;
				return false;
			}
			catch (const ErrorLogic& e)
			{
				_config.osDebug << std::format("論理エラー: {}", e.what()) << std::endl;
				return false;
			}
			catch (const ErrorCommand& e)
			{
				_config.osDebug << std::format("コマンドエラー: {}", e.what()) << std::endl;
				return false;
			}
			catch (const std::exception& e)
			{
				_config.osDebug << std::format("エラー: {}", e.what()) << std::endl;
				return false;
			}

			return true;
		}
	};
}
