from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/'classes/Chess.cpp').read_text(encoding='utf-8')
original=(root/'engine/OriginalAlgorithms.inc').read_text(encoding='utf-8')
def body(text,signature):
    start=text.index(signature)
    a=text.index('{',start); level=1; i=a+1
    while level:
        if text[i]=='{': level+=1
        if text[i]=='}': level-=1
        i+=1
    return text[a:i]
for signature in ['std::vector<BitMove> Chess::generateAllMoves','int Chess::negamax','int Chess::evaluateBoard']:
    assert body(src,signature)==body(original,signature),signature
print('Original move generation, Negamax and evaluation bodies unchanged.')
