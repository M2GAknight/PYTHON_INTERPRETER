#pragma once
#ifndef PYTHON_INTERPRETER_EVALVISITOR_H
#define PYTHON_INTERPRETER_EVALVISITOR_H

#include "Python3ParserBaseVisitor.h"
#include "Value.h"
#include "Func.h"
#include "int2048.h"
class EvalVisitor : public Python3ParserBaseVisitor
{
	inline std::string zhuanyi_string(const std::string &s)//对转义字符的处理
	{
		std::string r;
		for (size_t i = 0; i < s.size(); i++)
		{
			if (s[i] != '\\' || i + 1 >= s.size()) // ‘\\’用来表示‘\’
			{
				r += s[i];
				continue;
			}
			++i;//看'\'后的元素，以确保'\n','\t','\r'之类的正常按一个char录入
			switch (s[i])
			{
			case 'n':
				r += '\n';
				break;
			case 't':
				r += '\t';
				break;
			case 'r':
				r += '\r';
				break;
			case '\\':
				r += '\\';
				break;
			case '"':
				r += '"';
				break;
			case '\'':
				r += '\'';
				break;
			default:
				r += s[i];
				break;
			}
		}
		return r;
	}
	inline std::string doublekuohaocheck(const std::string &s)//f-string在的{{转译成{
	{
		std::string r;
		for (size_t i = 0; i < s.size(); ++i)
		{
			if ((s[i] == '{' || s[i] == '}') && i + 1 < s.size() && s[i + 1] == s[i])
				++i;
			r += s[i];
		}
		return r;
	}
	std::vector<std::map<std::string, Value>> bianliang;
	std::map<std::string, Func> func;
	void write_bianliang(std::string s, Value v)//曾经的一个BUG：曾经这里变量作用域调用的时候是从栈顶一个一个找到栈底没有再写入的，可是实际上大作业要求是只查函数自己的那层栈和全局栈。
	{
		if (bianliang[bianliang.size() - 1].find(s) != bianliang[bianliang.size() - 1].end())
		{
			bianliang[bianliang.size() - 1][s] = v;
			return;
		}
		if (bianliang[0].find(s) != bianliang[0].end())
		{
			bianliang[0][s] = v;
			return;
		}
		bianliang[bianliang.size() - 1][s] = v;
	}
	Value read_bianliang(std::string s)
	{
		if (bianliang[bianliang.size() - 1].find(s) != bianliang[bianliang.size() - 1].end())
		{
			return bianliang[bianliang.size() - 1][s];
		}
		if (bianliang[0].find(s) != bianliang[0].end())
		{
			return bianliang[0][s];
		}
		std::cout << "wanyuanshenwande";//一边玩原神一边编样例导致的
		exit(0);
	}
	bool truthy(const Value &v)
	{
		switch (v.tag)
		{
		case Value::NONE:
			return false;
		case Value::BOOL:
			return v.b;
		case Value::INT:
			return v.i != 0;
		case Value::FLOAT:
			return v.f != 0;
		case Value::STR:
			return !v.s.empty();
		default:
			return true;
		}
	}
	bool compare(const std::string &op, const Value &a, const Value &b)
	{
		if (a.tag == Value::STR && b.tag == Value::STR)
		{
			int c = a.s.compare(b.s);//compare是按照字典序进行比较
			if (op == "==")
				return c == 0;
			if (op == "!=")
				return c != 0;
			if (op == "<")
				return c < 0;
			if (op == ">")
				return c > 0;
			if (op == "<=")
				return c <= 0;
			return c >= 0;
		}

		if (a.tag == Value::NONE && b.tag == Value::NONE)
			return op == "==";

		auto isnum = [](const Value &v)
		{
			return v.tag == Value::BOOL || v.tag == Value::INT || v.tag == Value::FLOAT;
		};
		if (isnum(a) && isnum(b))
		{
			bool has_float = (a.tag == Value::FLOAT || b.tag == Value::FLOAT);

			if (!has_float)
			{
				sjtu::int2048 x = (a.tag == Value::BOOL) ? (a.b ? 1LL : 0LL) : a.i;
				sjtu::int2048 y = (b.tag == Value::BOOL) ? (b.b ? 1LL : 0LL) : b.i;
				if (op == "==")
					return x == y;
				if (op == "!=")
					return x != y;
				if (op == "<")
					return x < y;
				if (op == ">")
					return x > y;
				if (op == "<=")
					return x <= y;
				return x >= y;
			}

			double x = (a.tag == Value::FLOAT) ? a.f : sjtu::itold((a.tag == Value::BOOL) ? (a.b ? 1 : 0) : a.i);
			double y = (b.tag == Value::FLOAT) ? b.f : sjtu::itold((b.tag == Value::BOOL) ? (b.b ? 1 : 0) : b.i);
			if (op == "==")
				return x == y;
			if (op == "!=")
				return x != y;
			if (op == "<")
				return x < y;
			if (op == ">")
				return x > y;
			if (op == "<=")
				return x <= y;
			return x >= y;
		}
		return false;//无法强制转换的就返回false
	}
	Value negate(const Value &v)
	{
		if (v.tag == Value::INT)
			return Value::num(-v.i);
		else if (v.tag == Value::FLOAT)
			return Value::flt(-v.f);
		else if (v.tag == Value::BOOL)
			return Value::num(-(v.b ? 1LL : 0LL));
		else if (v.tag == Value::STR)
			return Value::num(0); // 作业保证不出现
		else
			return Value::num(0);
	}

	Value eval(antlr4::tree::ParseTree *n)
	{
		return std::any_cast<Value>(visit(n));
	}
	std::string vtostring(Value x)
	{
		if (x.tag == Value::INT)
			return sjtu::itos(x.i);
		else if (x.tag == Value::BOOL)
			return x.b ? "True" : "False";
		else if (x.tag == Value::FLOAT)
			return std::to_string(x.f);
		else if (x.tag == Value::STR)
			return x.s;
		else
			return "None";
	}
	std::any visitFile_input(Python3Parser::File_inputContext *ctx) override
	{
		bianliang.push_back({});
		for (auto s : ctx->stmt())
			visit(s);
		return {};
	}
	std::any visitStmt(Python3Parser::StmtContext *ctx) override
	{
		if (ctx->simple_stmt() != nullptr)
		{
			return visit(ctx->simple_stmt());
		}
		else
			return visit(ctx->compound_stmt());
	}
	std::any visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) override
	{
		return visit(ctx->small_stmt());
	}
	std::any visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) override
	{
		if (ctx->expr_stmt() != nullptr)//是一个表达式或者赋值语句
			return visit(ctx->expr_stmt());
		else
			return visit(ctx->flow_stmt());//是一个类似return一样的流程类
	}
	std::any visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) override
	{
		if (ctx->augassign() == nullptr && ctx->ASSIGN().size() == 0) // 就是一个简单的表达式（没有等号）
		{
			return visit(ctx->testlist()[0]);
		}
		else if (ctx->augassign() != nullptr) // 是一个包含类似'+=/-='之类的表达式,注意一开始想当然了没考虑这里还有大作业特供语法
		{

			std::string s = ctx->augassign()->getText();
			std::string op = s.substr(0, s.size() - 1);

			auto L = ctx->testlist()[0]->test();
			auto R = ctx->testlist()[1]->test();
			if (L.size() != R.size())
			{
				std::cout << "wanyuanshenwande";
				exit(0);
			}

			std::vector<Value> vals;
			for (size_t i = 0; i < L.size(); ++i)
			{
				Value cur = read_bianliang(L[i]->getText());
				Value d = eval(R[i]);
				if (op == "+")
					vals.push_back(cur + d);
				else if (op == "-")
					vals.push_back(cur - d);
				else
					vals.push_back(muldivmod(op, cur, d));
			}
			for (size_t i = 0; i < L.size(); ++i)
				write_bianliang(L[i]->getText(), vals[i]);
			return {};
		}
		else // 是一个赋值式，困难主要是连等和多变量赋值，如果是多变量的话x就是tuple
		{
			// TODO
			Value x = eval(ctx->testlist()[ctx->testlist().size() - 1]);
			for (int i = ctx->testlist().size() - 2; i >= 0; i--)
			{
				if (ctx->testlist()[i]->test().size() == 1)
				{
					std::string nname = ctx->testlist()[i]->test()[0]->getText();
					write_bianliang(nname, x);
				}
				else
				{
					// TODO:多变量组合解析
					auto seg = ctx->testlist()[i];
					if (x.tag != Value::TUPLE || x.items.size() != seg->test().size())
					{
						std::cout << "wanyuanshenwande";
						exit(0);
					}
					for (size_t k = 0; k < seg->test().size(); ++k)
						write_bianliang(seg->test()[k]->getText(), x.items[k]);
				}
			}
			return Value{};
		}
	}
	std::any visitTest(Python3Parser::TestContext *ctx) override
	{
		return visit(ctx->or_test());
	}
	std::any visitOr_test(Python3Parser::Or_testContext *ctx) override
	{
		if (ctx->and_test().size() == 1)
			return visit(ctx->and_test()[0]);
		for (auto x : ctx->and_test())
		{
			Value u = eval(x);
			if (truthy(u) == 1)
				return Value::boolean(1);
		}
		return Value::boolean(0);
	}
	virtual std::any visitAnd_test(Python3Parser::And_testContext *ctx) override
	{
		if (ctx->not_test().size() == 1)
			return visit(ctx->not_test()[0]);
		for (auto x : ctx->not_test())
		{
			Value u = eval(x);
			if (truthy(u) == 0)
				return Value::boolean(0);
		}
		return Value::boolean(1);
	}
	std::any visitNot_test(Python3Parser::Not_testContext *ctx) override
	{
		if (ctx->not_test() != nullptr)//注意要判断有没有取反符号
		{
			Value u = eval(ctx->not_test());
			u = Value::boolean(!truthy(u));
			return u;
		}
		return visit(ctx->comparison());
	}
	std::any visitComparison(Python3Parser::ComparisonContext *ctx) override
	{
		if (ctx->comp_op().size() == 0)
			return visit(ctx->arith_expr()[0]);
		Value _old = eval(ctx->arith_expr()[0]);
		for (int i = 1; i < ctx->arith_expr().size(); i++)
		{
			Value _new = eval(ctx->arith_expr()[i]);
			if (!compare((ctx->comp_op()[i - 1]->getText()), _old, _new))
				return Value::boolean(0);
			_old = _new;
		}
		return Value::boolean(1);
	}
	std::any visitComp_op(Python3Parser::Comp_opContext *ctx) override
	{
		return Value::str(ctx->getText());
	}
	std::any visitArith_expr(Python3Parser::Arith_exprContext *ctx) override
	{
		if (ctx->addorsub_op().size() == 0)
			return visit(ctx->term()[0]);
		// TODO:加减法运算
		Value ans;
		auto p = ctx->term();
		auto q = ctx->addorsub_op();
		if (q[0]->getText() == "+")
		{
			Value a = eval(p[0]);
			Value b = eval(p[1]);
			ans = a + b; // 这里曾经直接写eval(p[0])+eval(p[1]),但是问题在于这样两边访问的顺序就不确定了
		}

		else
		{
			Value a = eval(p[0]);
			Value b = eval(p[1]);
			ans = a - b;
		}

		for (int i = 2; i < p.size(); i++)
		{
			if (q[i - 1]->getText() == "+")
				ans = ans + eval(p[i]);
			else
				ans = ans - eval(p[i]);
		}
		return ans;
	}
	std::any visitAddorsub_op(Python3Parser::Addorsub_opContext *ctx) override
	{
		return Value::str(ctx->getText());
	}
	std::any visitTerm(Python3Parser::TermContext *ctx) override
	{
		if (ctx->muldivmod_op().size() == 0)
			return visit(ctx->factor()[0]);
		Value ans;
		auto p = ctx->factor();
		auto q = ctx->muldivmod_op();
		Value a = eval(p[0]);
		Value b = eval(p[1]);
		ans = muldivmod(q[0]->getText(), a, b);
		for (int i = 2; i < p.size(); i++)
		{
			ans = muldivmod(q[i - 1]->getText(), ans, eval(p[i]));
		}
		return ans;
	}
	std::any visitMuldivmod_op(Python3Parser::Muldivmod_opContext *ctx) override
	{
		return Value::str(ctx->getText());
	}
	std::any visitFactor(Python3Parser::FactorContext *ctx) override//可能前面有正负号
	{
		if (ctx->MINUS() != nullptr)//有符号就递归下一层factor
		{
			return negate(eval(ctx->factor()));
		}
		else if (ctx->ADD() != nullptr)
			return visit(ctx->factor());
		return visit(ctx->atom_expr());
	}
	std::any visitTestlist(Python3Parser::TestlistContext *ctx) override
	{
		if (ctx->COMMA().empty())//如果没有逗号就不会用tuple来存
			return visit(ctx->test(0));
		Value t;
		t.tag = Value::TUPLE;
		for (auto *x : ctx->test())
			t.items.push_back(eval(x));
		return t;
	}
	std::any visitAtom_expr(Python3Parser::Atom_exprContext *ctx) override//直接在这里解决函数，因为这里是最小的可以同时拥有函数名和调用值的节点了
	{
		if (ctx->trailer() == nullptr)//没有调用
			return visit(ctx->atom());
		std::string fname = ctx->atom()->getText();

		std::vector<Value> args;
		std::map<std::string, Value> kw;
		auto al = ctx->trailer()->arglist();
		if (al != nullptr)
			for (auto *a : al->argument())
			{
				if (a->ASSIGN() != nullptr)
					kw[a->test(0)->getText()] = eval(a->test(1));//kw：关键字索引的记录
				else
					args.push_back(eval(a->test(0)));//按源码顺序排列
			}
		if (fname == "print")//理论上print(3,3)要生成3 3
		{
			for (int i = 0; i < args.size(); ++i)
			{
				if (i != 0)
					std::cout << ' ';
				std::cout << vtostring(args[i]);
			}
			std::cout << '\n';
			return Value{};
		}
		if (fname == "int")//强制类型转换为int2048
		{ // TODO

			Value x = args[0];
			if (x.tag == Value::BOOL)
			{
				x.tag = Value::INT;
				x.i = sjtu::int2048(x.b ? 1LL : 0LL);
			}
			else if (x.tag == Value::FLOAT)
			{
				x.tag = Value::INT;
				x.i = sjtu::int2048((long long)x.f);
			}
			else if (x.tag == Value::STR)
			{
				x.tag = Value::INT;
				x.i = sjtu::int2048(x.s);
			}
			return x; // tag 本来就是 INT 时原样返回
		}
		else if (fname == "float")
		{
			Value x = args[0];
			if (x.tag == Value::BOOL)
				x.f = x.b ? 1.0 : 0.0;
			else if (x.tag == Value::INT)
				x.f = sjtu::itold(x.i);
			else if (x.tag == Value::STR)
				x.f = std::stod(x.s);
			x.tag = Value::FLOAT;
			return x;
		}
		else if (fname == "str")
		{
			Value x = args[0];
			x.s = vtostring(x);
			x.tag = Value::STR;
			return x;
		}
		else if (fname == "bool")
		{
			Value x = args[0];
			x.b = truthy(x);
			x.tag = Value::BOOL;
			return x;
		}
		else
		{
			Value ans = {};
			if (func.find(fname) == func.end())
			{
				std::cout << "wanyuanshenwande";
				exit(0);
			}
			auto f = func[fname];
			bianliang.push_back({});
			for (int i = 0; i < f.FuncBL.size(); i++) // 这里一开始有个bug：由于形参不能遮蔽实参，所以这里不能用writebianliang，不然有可能去改实参了
			{
				const std::string &nm = f.FuncBL[i].name;
				auto it = kw.find(nm);
				if (i < args.size())//这里其实用了grammar里“位置参数必须出现在关键字参数之前”
					bianliang.back()[nm] = args[i];
				else if (it != kw.end())
					bianliang.back()[nm] = it->second;
				else//最后再判默认
					bianliang.back()[nm] = f.FuncBL[i].moren;
			}
			try
			{
				visit(f.body);
			}
			catch (ReturnSign &sig)
			{
				ans = sig.v;
			}
			bianliang.pop_back();//最后销毁该层变量栈
			return ans;
		}
		return {};
	}
	std::any visitAtom(Python3Parser::AtomContext *ctx) override
	{//八种形态：名字、数字、连续字符串、None/True/False、括号表达式、f-string
		if (ctx->NAME() != nullptr)
		{
			return read_bianliang(ctx->NAME()->getText());
		}
		if (ctx->NUMBER() != nullptr)
		{
			std::string s = ctx->NUMBER()->getText();
			if (s.find('.') != std::string::npos)//有小数点就按照floor来记
				return Value::flt(std::stod(s));
			return Value::num(sjtu::int2048(s));
		}
		if (!ctx->STRING().empty())
		{
			std::string body;
			for (auto *t : ctx->STRING())
			{
				std::string s = t->getText();//注意这里的s会包含两侧的引号
				body += zhuanyi_string(s.substr(1, s.size() - 2));
			}
			return Value::str(body);
		}
		if (ctx->TRUE() != nullptr)
			return Value::boolean(true);
		if (ctx->FALSE() != nullptr)
			return Value::boolean(false);
		if (ctx->NONE() != nullptr)
			return Value{};

		if (ctx->test() != nullptr)
			return visit(ctx->test());
		if (ctx->format_string() != nullptr)
			return visit(ctx->format_string());
		return Value::str("");
	}
	std::any visitFormat_string(Python3Parser::Format_stringContext *ctx) override
	{
		std::string s;
		for (auto *ch : ctx->children) // 顺序就是原文顺序，如果分开枚举两类节点的话顺序就乱了
		{
			auto *t = dynamic_cast<antlr4::tree::TerminalNode *>(ch);
			if (t != nullptr && t->getSymbol()->getType() == Python3Parser::FORMAT_STRING_LITERAL)//说明这个节点要按照普通的字符串内容那样原样存进去
				s += doublekuohaocheck(zhuanyi_string(ch->getText()));
			else if (t == nullptr)//说明这个节点是{}内那种要求值的节点
				s += vtostring(eval(ch));
			else
				continue;
		}
		return Value::str(s);
	}
	std::any visitSuite(Python3Parser::SuiteContext *ctx) override
	{
		if (ctx->simple_stmt() != nullptr)
		{
			return visit(ctx->simple_stmt());
		}
		else
		{
			for (auto x : ctx->stmt())
			{
				visit(x);
			}
			return Value{};
		}
	}
	std::any visitIf_stmt(Python3Parser::If_stmtContext *ctx) override
	{
		auto p = ctx->test();
		auto q = ctx->suite();
		Value x = eval(p[0]);
		if (truthy(x))
			return (visit(q[0]));
		for (int i = 1; i < p.size(); i++)//看后面有没有跟elif
		{
			x = eval(p[i]);
			if (truthy(x))
				return visit(q[i]);
		}
		if (ctx->ELSE() != nullptr)
			return visit(q[q.size() - 1]);
		return Value{};
	}
	std::any visitWhile_stmt(Python3Parser::While_stmtContext *ctx) override
	{
		while (truthy(eval(ctx->test())))
		{
			try
			{
				visit(ctx->suite());
			}
			catch (BreakSign &)
			{
				break;
			}
			catch (ContinueSign &)
			{
				continue;
			}
		}
		return Value{};
	}
	std::any visitFuncdef(Python3Parser::FuncdefContext *ctx) override
	{
		auto p = ctx->parameters()->typedargslist();
		func[ctx->NAME()->getText()].body = ctx->suite();
		if (p == nullptr)
			return Value{};
		int n = p->tfpdef().size(), m = p->test().size();//一共n个变量，其中后m个是有默认值的。
		for (int i = 0; i < n - m; i++)
		{
			funcbl x;
			x.name = p->tfpdef()[i]->getText();
			func[ctx->NAME()->getText()].FuncBL.push_back(x);
		}
		for (int i = n - m; i < n; i++)
		{
			funcbl x;
			x.name = p->tfpdef()[i]->getText();
			x.hasmoren = 1;
			x.moren = eval(p->test()[i - n + m]);
			func[ctx->NAME()->getText()].FuncBL.push_back(x);
		}
		return Value{};
	}
	std::any visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) override
	{
		if (ctx->testlist() != nullptr)
			throw ReturnSign{eval(ctx->testlist())};
		throw ReturnSign{Value{}};
	}
	std::any visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) override
	{
		throw BreakSign{};
	}
	std::any visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) override
	{
		throw ContinueSign{};
	}
};
// TODO: override all methods of Python3ParserBaseVisitor

#endif // PYTHON_INTERPRETER_EVALVISITOR_H
