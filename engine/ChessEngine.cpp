#include "ChessEngine.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include "../classes/bitboard.h"

// Private linkage: desktop legacy code also includes the original magic header.
namespace {
#include "../classes/MagicBitBoard.h"
enum ChessPiece { NoPiece,Pawn,Knight,Bishop,Rook,Queen,King };
class Chess {
public:
    std::vector<BitMove> generateAllMoves(const std::string&,int);
    int evaluateBoard(const std::string&);
    int negamax(std::string&,int,int,int,int);
    int _countMoves=0;
};
#include "OriginalAlgorithms.inc"
Chess chess;
bool magicReady=false;
void initChess(){if(!magicReady){initMagicBitboards();magicReady=true;}}
bool validBoard(const std::string& b,int side){return (side==1||side==-1)&&b.size()==64&&b.find_first_not_of("0PNBRQKpnbrqk")==std::string::npos&&std::count(b.begin(),b.end(),'K')==1&&std::count(b.begin(),b.end(),'k')==1;}
int originalNodes=0, originalScore=0;
namespace legalchess {
struct Position {
    std::string b="RNBQKBNRPPPPPPPP"+std::string(32,'0')+"pppppppprnbqkbnr";
    int side=1, rights=15, ep=-1, half=0, full=1;
};
struct Move {int from,to,promo=0,flag=0;}; // promo 1 Q,2 R,3 B,4 N; flag 1 ep,2 castle
static int color(char p){return p=='0'?0:(isWhitePieceChar(p)?1:-1);}
static int rookRight(int s){switch(s){case 7:return 1;case 0:return 2;case 63:return 4;case 56:return 8;default:return 0;}}
static bool attacked(const Position& p,int target,int by){
    if(target<0||target>=64)return true;
    uint64_t occ=0, pawns=0, knights=0,bishops=0,rooks=0,queens=0,kings=0;
    for(int i=0;i<64;i++){char c=p.b[i];if(c=='0')continue;uint64_t bit=1ULL<<i;occ|=bit;if(color(c)!=by)continue;
        switch(std::toupper((unsigned char)c)){case 'P':pawns|=bit;break;case 'N':knights|=bit;break;case 'B':bishops|=bit;break;case 'R':rooks|=bit;break;case 'Q':queens|=bit;break;case 'K':kings|=bit;break;}}
    int rank=target/8-by,file=target%8;
    if(rank>=0&&rank<8){if(file>0&&(pawns&(1ULL<<(rank*8+file-1))))return true;if(file<7&&(pawns&(1ULL<<(rank*8+file+1))))return true;}
    return (KnightAttacks[target]&knights)||(KingAttacks[target]&kings)||
        (getRookAttacks(target,occ)&(rooks|queens))||(getBishopAttacks(target,occ)&(bishops|queens));
}
static bool check(const Position& p,int side){auto i=p.b.find(side==1?'K':'k');return i==std::string::npos||attacked(p,int(i),-side);}
static Position apply(const Position& p,const Move& m){
    Position q=p;char piece=q.b[m.from],captured=q.b[m.to];
    q.b[m.from]='0';q.b[m.to]=piece;
    if(m.promo){char promotion="0QRBN"[m.promo];q.b[m.to]=p.side==1?promotion:char(std::tolower((unsigned char)promotion));}
    if(m.flag==1)q.b[m.to-8*p.side]='0';
    if(m.flag==2){int rf=m.to>m.from?m.from+3:m.from-4,rt=m.to>m.from?m.from+1:m.from-1;q.b[rt]=q.b[rf];q.b[rf]='0';}
    char type=char(std::toupper((unsigned char)piece));
    if(type=='K')q.rights&=~(p.side==1?3:12);
    if(type=='R')q.rights&=~rookRight(m.from);
    if(std::toupper((unsigned char)captured)=='R')q.rights&=~rookRight(m.to);
    q.ep=type=='P'&&std::abs(m.to-m.from)==16?(m.from+m.to)/2:-1;
    q.half=type=='P'||captured!='0'||m.flag==1?0:p.half+1;
    q.full=p.full+(p.side==-1);q.side=-p.side;return q;
}
static std::vector<Move> moves(const Position& p){
    std::vector<Move> out;out.reserve(64);
    auto add=[&](Move m){if(std::toupper((unsigned char)p.b[m.to])=='K')return;
        if(!check(apply(p,m),p.side))out.push_back(m);};
    // The original generator still supplies every ordinary candidate.
    for(auto m:chess.generateAllMoves(p.b,p.side)){
        if(std::toupper((unsigned char)p.b[m.from])=='P'&&(m.to/8==0||m.to/8==7)){
            for(int promo=1;promo<=4;promo++)add({m.from,m.to,promo,0});
        }else add({m.from,m.to,0,0});
    }
    if(p.ep>=0&&p.ep<64&&p.b[p.ep]=='0'){
        int rank=p.ep/8-p.side,file=p.ep%8;
        if(rank>=0&&rank<8&&p.b[p.ep-8*p.side]==(p.side==1?'p':'P'))
            for(int d:{-1,1})if(file+d>=0&&file+d<8){
                int from=rank*8+file+d;
                if(p.b[from]==(p.side==1?'P':'p'))add({from,p.ep,0,1});
            }
    }
    int home=p.side==1?4:60,mask=p.side==1?1:4;char king=p.side==1?'K':'k',rook=p.side==1?'R':'r';
    if(p.b[home]==king&&!check(p,p.side)){
        // Test transit with the king actually moved (vacating the origin).
        if((p.rights&mask)&&p.b[home+3]==rook&&p.b[home+1]=='0'&&p.b[home+2]=='0'&&
            !check(apply(p,{home,home+1,0,0}),p.side))add({home,home+2,0,2});
        if((p.rights&(mask*2))&&p.b[home-4]==rook&&p.b[home-1]=='0'&&p.b[home-2]=='0'&&p.b[home-3]=='0'&&
            !check(apply(p,{home,home-1,0,0}),p.side))add({home,home-2,0,2});
    }
    return out;
}
static std::string square(int s){return std::string(1,char('a'+s%8))+char('1'+s/8);}
static std::string uci(const Move& m){return square(m.from)+square(m.to)+(m.promo?std::string(1,"0qrbn"[m.promo]):"");}
static std::string key(const Position& p,const std::vector<Move>& legal){
    int ep=-1;for(auto m:legal)if(m.flag==1){ep=p.ep;break;}
    return p.b+":"+std::to_string(p.side)+":"+std::to_string(p.rights)+":"+std::to_string(ep);
}
static bool insufficient(const Position& p){
    int n=0,b=0,shade=-1;bool same=true;
    for(int i=0;i<64;i++){char c=char(std::toupper((unsigned char)p.b[i]));if(c=='0'||c=='K')continue;
        if(c!='N'&&c!='B')return false;
        n++;if(c=='B'){b++;int s=(i/8+i%8)%2;if(shade>=0&&shade!=s)same=false;shade=s;}}
    return n<=1||(b==n&&same);
}
static int repeats(const std::vector<std::string>& keys,const std::string& k){return int(std::count(keys.begin(),keys.end(),k));}
// 0 ongoing, 1 white wins, 2 black wins, 3 stalemate, 4 material, 5 75 moves, 6 fivefold, 7 claimed.
static int outcome(const Position& p,const std::vector<Move>& legal,const std::vector<std::string>& keys){
    if(legal.empty())return check(p,p.side)?(p.side==1?2:1):3;
    if(insufficient(p))return 4;
    if(p.half>=150)return 5;
    if(repeats(keys,key(p,legal))>=5)return 6;
    return 0;
}
static bool claimable(const Position& p,const std::vector<Move>& legal,const std::vector<std::string>& keys){
    return p.half>=100||repeats(keys,key(p,legal))>=3;
}
static int nodes=0,completed=0,score=0;
static bool aborted=false;
// Desktop can afford a larger search; keep the browser worker bounded.
// Identical node allowance for native and browser searches.
static constexpr int budget=5000000;
static constexpr int mate=1000000;
static void order(const Position& p,std::vector<Move>& ms){
    auto val=[](char c){switch(std::toupper((unsigned char)c)){case 'P':return 100;case 'N':return 200;case 'B':return 230;case 'R':return 400;case 'Q':return 900;default:return 0;}};
    auto priority=[&](const Move& m){return 10*val(p.b[m.to])-(p.b[m.to]!='0'?val(p.b[m.from]):0)+(m.promo?val("0QRBN"[m.promo]):0)+(m.flag==1?900:0);};
    std::stable_sort(ms.begin(),ms.end(),[&](const Move&a,const Move&b){return priority(a)>priority(b);});
}
// Adaptation of upstream Negamax recurrence to full position state.
// Same evaluation and sign convention; terminal handling and legal children added.
static int search(const Position& p,int depth,int alpha,int beta,int ply,std::vector<std::string>& keys){
    if(++nodes>budget){aborted=true;return 0;}
    auto ms=moves(p);auto k=key(p,ms);keys.push_back(k);
    int end=outcome(p,ms,keys),value;
    if(end)value=end<=2?-mate+ply:0;
    else if(depth==0)value=p.side*chess.evaluateBoard(p.b);
    else {
        int best=claimable(p,ms,keys)?0:-mate*2;
        alpha=std::max(alpha,best);order(p,ms);
        if(alpha<beta)for(auto m:ms){int v=-search(apply(p,m),depth-1,-beta,-alpha,ply+1,keys);
            if(aborted)break;
            best=std::max(best,v);alpha=std::max(alpha,v);if(alpha>=beta)break;}
        value=best;
    }
    keys.pop_back();return value;
}
static Position live;
static std::vector<Position> history;
static std::vector<std::string> keys,log;
static bool claimed=false;
static std::string result;
static void reset(){initChess();live=Position{};history={live};keys={key(live,moves(live))};log.clear();claimed=false;nodes=completed=score=0;}
static void push(Move m){log.push_back(uci(m));live=apply(live,m);history.push_back(live);keys.push_back(key(live,moves(live)));}
static int status(){return claimed?7:outcome(live,moves(live),keys);}
static bool play(const std::string& text){
    if(status())return false;
    for(auto m:moves(live))if(uci(m)==text){push(m);return true;}
    return false;
}
static bool ai(int depth){
    if(status()||depth<1||depth>8)return false;
    auto ms=moves(live);if(ms.empty())return false;
    if(claimable(live,ms,keys)){claimed=true;return true;}
    order(live,ms);Move best=ms.front();nodes=completed=score=0;aborted=false;
    for(int d=1;d<=depth;d++){
        int bestVal=-mate*2;Move candidate=best;
        for(auto m:ms){int v=-search(apply(live,m),d-1,-mate*2,-bestVal,1,keys);if(aborted)break;
            if(v>bestVal){bestVal=v;candidate=m;}}
        if(aborted)break;
        best=candidate;score=bestVal;completed=d;
        auto it=std::find_if(ms.begin(),ms.end(),[&](Move m){return uci(m)==uci(best);});if(it!=ms.end())std::rotate(ms.begin(),it,it+1);
        if(std::abs(score)>=mate-100)break;
    }
    push(best);return true;
}
static const char* snapshot(){
    auto ms=moves(live);int end=claimed?7:outcome(live,ms,keys);
    std::ostringstream o;o<<"{\"board\":\""<<live.b<<"\",\"side\":"<<live.side<<",\"status\":"<<end<<",\"check\":"<<(check(live,live.side)?"true":"false")<<",\"claim\":"<<(!end&&claimable(live,ms,keys)?"true":"false")<<",\"moves\":[";
    bool first=true;if(!end)for(auto m:ms){if(!first)o<<',';first=false;o<<'"'<<uci(m)<<'"';}
    o<<"],\"history\":[";first=true;for(auto& m:log){if(!first)o<<',';first=false;o<<'"'<<m<<'"';}
    o<<"],\"nodes\":"<<nodes<<",\"depth\":"<<completed<<",\"score\":"<<score<<'}';result=o.str();return result.c_str();
}
static void undo(){
    if(history.size()<=1){claimed=false;return;}
    do{history.pop_back();keys.pop_back();log.pop_back();}while(history.size()>1&&history.back().side==-1);
    live=history.back();claimed=false;nodes=completed=score=0;
}

static bool parseAnalysisFen(const std::string& text,Position& p,std::string& error){
    std::istringstream in(text);std::string placement,turn,rights,ep,half,full,extra;
    auto reject=[&](const char* msg){error=msg;return false;};
    if(!(in>>placement>>turn>>rights>>ep>>half>>full)||(in>>extra))return reject("FEN must contain six fields.");
    p.b.assign(64,'0');int rank=7,file=0;
    for(char c:placement){
        if(c=='/'){if(file!=8||rank<=0)return reject("Invalid board ranks.");rank--;file=0;continue;}
        if(c>='1'&&c<='8'){file+=c-'0';if(file>8)return reject("Invalid rank width.");continue;}
        if(std::string("PNBRQKpnbrqk").find(c)==std::string::npos||file>=8)return reject("Invalid piece or rank width.");
        p.b[rank*8+file++]=c;
    }
    if(rank!=0||file!=8||!validBoard(p.b,1))return reject("Use eight ranks and exactly one king per color.");
    if(turn!="w"&&turn!="b")return reject("Invalid side to move.");
    p.side=turn=="w"?1:-1;p.rights=0;
    if(rights!="-")for(char c:rights){
        auto i=std::string("KQkq").find(c);if(i==std::string::npos||(p.rights&(1<<i)))return reject("Invalid castling rights.");
        p.rights|=1<<i;
    }
    if(((p.rights&3)&&p.b[4]!='K')||((p.rights&12)&&p.b[60]!='k')||((p.rights&1)&&p.b[7]!='R')||((p.rights&2)&&p.b[0]!='R')||((p.rights&4)&&p.b[63]!='r')||((p.rights&8)&&p.b[56]!='r'))return reject("Castling rights require the king and rook on their home squares.");
    auto number=[](const std::string& s,int& out){if(s.empty()||s.size()>8||s.find_first_not_of("0123456789")!=std::string::npos)return false;out=std::stoi(s);return true;};
    if(!number(half,p.half)||!number(full,p.full)||p.full<1)return reject("Invalid move counters.");
    p.ep=-1;
    if(ep!="-"){
        if(ep.size()!=2||ep[0]<'a'||ep[0]>'h'||ep[1]!=(p.side==1?'6':'3'))return reject("Invalid en passant target for this turn.");
        p.ep=(ep[1]-'1')*8+ep[0]-'a';
        if(p.b[p.ep]!='0'||p.b[p.ep-8*p.side]!=(p.side==1?'p':'P')||p.b[p.ep+8*p.side]!='0'||p.half!=0)return reject("En passant target must follow a pawn double-step.");
    }
    for(int i=0;i<64;i++)if((i<8||i>=56)&&(p.b[i]=='P'||p.b[i]=='p'))return reject("Pawns cannot occupy the first or eighth rank.");
    for(int s:{1,-1}){int count=0,pawns=0;for(char c:p.b)if(color(c)==s){count++;if(c=='P'||c=='p')pawns++;}
        if(count>16||pawns>8)return reject("Too many pieces or pawns for one color.");
    }
    if(check(p,-p.side))return reject("The side not to move cannot already be in check.");
    return true;
}
// Analysis uses a local position and history. Preserve live-game telemetry as well.
static std::string analyzePosition(const std::string& fenText,int requestedSide,int depth){
    initChess();Position p;std::string error;
    auto fail=[](const std::string& s){return std::string("{\"error\":\"")+s+"\"}";};
    if(depth<1||depth>8||(requestedSide!=1&&requestedSide!=-1))return fail("Invalid analysis depth or side.");
    if(!parseAnalysisFen(fenText,p,error))return fail(error);
    bool hypothetical=p.side!=requestedSide;
    if(hypothetical){p.side=requestedSide;p.ep=-1;if(check(p,-p.side))return fail("This side cannot legally move next: the other king is already in check.");}
    auto ms=moves(p);std::vector<std::string> localKeys={key(p,ms)};
    int end=outcome(p,ms,localKeys),rootScore=0,done=0,visited=0;std::string bestMove;
    if(end){rootScore=end<=2?-mate:0;}
    else{
        int oldNodes=nodes,oldCompleted=completed,oldScore=score;bool oldAborted=aborted;
        nodes=0;aborted=false;order(p,ms);Move best=ms.front();
        // Same root search and iterative deepening as playable AI. Unlike the game,
        // analyze legal moves even when a draw claim is available, reporting it separately.
        for(int d=1;d<=depth;d++){
            int bestVal=-mate*2;Move candidate=best;
            for(auto m:ms){int v=-search(apply(p,m),d-1,-mate*2,-bestVal,1,localKeys);if(aborted)break;if(v>bestVal){bestVal=v;candidate=m;}}
            if(aborted)break;
            best=candidate;rootScore=bestVal;done=d;
            auto it=std::find_if(ms.begin(),ms.end(),[&](Move m){return uci(m)==uci(best);});if(it!=ms.end())std::rotate(ms.begin(),it,it+1);
            if(std::abs(rootScore)>=mate-100)break;
        }
        bestMove=uci(best);visited=nodes;
        nodes=oldNodes;completed=oldCompleted;score=oldScore;aborted=oldAborted;
    }
    bool drawAvailable=!end&&claimable(p,ms,localKeys);
    int effective=drawAvailable?std::max(rootScore,0):rootScore;
    std::ostringstream o;o<<"{\"side\":"<<p.side<<",\"hypothetical\":"<<(hypothetical?"true":"false")
      <<",\"score\":"<<effective*p.side<<",\"staticScore\":"<<chess.evaluateBoard(p.b)
      <<",\"bestMove\":\""<<bestMove<<"\",\"depth\":"<<done<<",\"nodes\":"<<visited<<",\"status\":"<<end
      <<",\"legalMoves\":"<<ms.size()<<",\"claim\":"<<(drawAvailable?"true":"false")
      <<",\"claimPreferred\":"<<(drawAvailable&&rootScore<0?"true":"false")<<"}";
    return o.str();
}

#ifdef NATIVE_TEST
static Position fen(const std::string& text){
    std::istringstream in(text);std::string placement,side,rights,ep;Position p;p.b.assign(64,'0');in>>placement>>side>>rights>>ep>>p.half>>p.full;
    int rank=7,file=0;for(char c:placement){if(c=='/'){rank--;file=0;}else if(c>='1'&&c<='8')file+=c-'0';else p.b[rank*8+file++]=c;}
    p.side=side=="w"?1:-1;p.rights=(rights.find('K')!=std::string::npos?1:0)|(rights.find('Q')!=std::string::npos?2:0)|(rights.find('k')!=std::string::npos?4:0)|(rights.find('q')!=std::string::npos?8:0);
    p.ep=ep=="-"?-1:(ep[1]-'1')*8+ep[0]-'a';return p;
}
static uint64_t perft(const Position& p,int depth){if(!depth)return 1;uint64_t total=0;for(auto m:moves(p))total+=perft(apply(p,m),depth-1);return total;}
static bool has(const Position& p,const std::string& u){for(auto m:moves(p))if(uci(m)==u)return true;return false;}
static Position step(const Position& p,const std::string& u){for(auto m:moves(p))if(uci(m)==u)return apply(p,m);throw std::runtime_error("missing move "+u);}
static void tests(){
    reset();Position p;
    assert(perft(p,1)==20&&perft(p,2)==400&&perft(p,3)==8902&&perft(p,4)==197281);
    auto kiwi=fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    assert(perft(kiwi,1)==48&&perft(kiwi,2)==2039&&perft(kiwi,3)==97862);
    auto endgame=fen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    assert(perft(endgame,1)==14&&perft(endgame,2)==191&&perft(endgame,3)==2812);
    auto pinned=fen("k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1");
    assert(!has(pinned,"e2f2")&&has(pinned,"e2e8"));
    auto castles=fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    assert(has(castles,"e1g1")&&has(castles,"e1c1"));
    auto castled=step(castles,"e1g1");assert(castled.b[6]=='K'&&castled.b[5]=='R'&&!(castled.rights&3));
    auto transit=fen("k4r2/8/8/8/8/8/8/R3K2R w KQ - 0 1");assert(!has(transit,"e1g1"));
    auto ep=fen("k7/8/8/3pP3/8/8/8/4K3 w - d6 0 1");assert(has(ep,"e5d6")&&step(ep,"e5d6").b[35]=='0');
    auto epPin=fen("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");assert(!has(epPin,"e5d6"));
    auto promo=fen("7k/P7/8/8/8/8/8/4K3 w - - 0 1");for(char c:std::string("qrbn"))assert(has(promo,std::string("a7a8")+c));assert(step(promo,"a7a8n").b[56]=='N');
    auto matePos=fen("7k/6Q1/6K1/8/8/8/8/8 b - - 0 1");assert(outcome(matePos,moves(matePos),{})==1);
    auto stale=fen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");assert(outcome(stale,moves(stale),{})==3);
    auto bare=fen("7k/8/8/8/8/8/8/K7 w - - 0 1");assert(outcome(bare,moves(bare),{})==4);
    auto draw=fen("7k/8/8/8/8/8/R7/K7 w - - 150 76");assert(outcome(draw,moves(draw),{})==5);
    reset();for(int i=0;i<4;i++){assert(play("g1f3")&&play("g8f6")&&play("f3g1")&&play("f6g8"));if(i==1)assert(claimable(live,moves(live),keys));}assert(status()==6);
    reset();assert(!play("e2e5"));assert(play("e2e4"));auto replies=moves(live);assert(ai(3));bool found=false;for(auto m:replies)if(uci(m)==log.back())found=true;assert(found&&live.side==1&&nodes>0&&completed>0);undo();assert(live.b==Position{}.b&&log.empty());
    const std::string before=snapshot();
    auto white=analyzePosition("7k/8/8/8/8/8/Q7/K7 w - - 0 1",1,2);
    assert(white.find("\"bestMove\":\"")!=std::string::npos&&white.find("\"depth\":2")!=std::string::npos);
    assert(snapshot()==before);
    auto invalid=analyzePosition("8/8/8/8/8/8/8/8 w - - 0 1",1,2);assert(invalid.find("\"error\"")!=std::string::npos);
    auto checkMate=analyzePosition("7k/6Q1/6K1/8/8/8/8/8 b - - 0 1",-1,2);assert(checkMate.find("\"status\":1")!=std::string::npos);
    assert(analyzePosition("7k/6Q1/6K1/8/8/8/8/8 b - - 0 1",1,2).find("\"error\"")!=std::string::npos);
    auto other=analyzePosition("7k/8/8/8/8/8/Q7/K7 w - - 0 1",-1,2);assert(other.find("\"hypothetical\":true")!=std::string::npos);
    std::cout<<"Custom FEN analysis, terminal positions, hypothetical turn and game-state isolation passed.\n";
    std::cout<<"Legal chess: 3 perft positions, castling, pins, en passant, promotion, mate/stalemate, draws, legal AI and undo passed.\n";
}
#endif
}

} // private implementation

namespace ChessEngine {
void reset(){legalchess::reset();}
const std::string& board(){return legalchess::live.b;}
int side(){return legalchess::live.side;}
std::vector<std::string> legalMoves(){std::vector<std::string> out;if(!legalchess::status())for(auto m:legalchess::moves(legalchess::live))out.push_back(legalchess::uci(m));return out;}
bool play(const std::string& move){return legalchess::play(move);}
bool ai(int depth){return legalchess::ai(depth);}
int status(){return legalchess::status();}
bool inCheck(){return legalchess::check(legalchess::live,side());}
bool canClaim(){using namespace legalchess;return !status()&&claimable(live,moves(live),keys);}
bool claim(){if(!canClaim())return false;legalchess::claimed=true;return true;}
void undo(){legalchess::undo();}
int nodes(){return legalchess::nodes;}
int completedDepth(){return legalchess::completed;}
int score(){return legalchess::score;}
std::string snapshot(){return legalchess::snapshot();}
std::string analyzePosition(const std::string& fen,int side,int depth){return legalchess::analyzePosition(fen,side,depth);}
int originalEvaluation(const std::string& b){return validBoard(b,1)?chess.evaluateBoard(b):0;}
int originalMoveCount(const std::string& b,int side){if(!validBoard(b,side))return -1;initChess();return int(chess.generateAllMoves(b,side).size());}
int originalAnalyze(const std::string& b,int side,int depth){
    originalNodes=originalScore=0;
    if(!validBoard(b,side)||depth<1||depth>3)return -1;
    initChess();std::string state=b;chess._countMoves=0;
    int bestVal=negInfinite,best=-1;
    for(auto move:chess.generateAllMoves(state,side)){
        char saved=state[move.to],piece=state[move.from];
        state[move.to]=piece;state[move.from]='0';
        int value=-chess.negamax(state,depth-1,-posInfinite,-negInfinite,-side);
        state[move.from]=piece;state[move.to]=saved;
        if(value>bestVal){bestVal=value;best=move.from*64+move.to;}
    }
    originalNodes=chess._countMoves;originalScore=best<0?0:bestVal;return best;
}
int analysisNodes(){return originalNodes;}
int analysisScore(){return originalScore;}
void runTests(){
#ifdef NATIVE_TEST
    legalchess::tests();
    reset();
    const auto start=board();
    assert(originalMoveCount(start,1)==20&&originalMoveCount(start,-1)==20);
    assert(originalEvaluation(start)==0);
    for(int sq=0;sq<64;sq++){
        uint64_t x=0x9e3779b97f4a7c15ULL;
        for(int j=0;j<64;j++){x^=x<<13;x^=x>>7;x^=x<<17;assert(getRookAttacks(sq,x)==ratt(sq,x));assert(getBishopAttacks(sq,x)==batt(sq,x));}
    }
    assert(originalAnalyze(start,1,2)>=0&&analysisNodes()>0);
    std::cout<<"Shared chess core and original algorithms passed.\n";
#endif
}
}
