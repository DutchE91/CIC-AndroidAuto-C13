import json,re,sys
j=json.load(open(sys.argv[1],encoding='utf-8'))
src=open(sys.argv[2],encoding='utf-8',newline='').read()
L=len(j['kAapLangName']); t=j['kAapTexts']; assert len(t)%L==0
def q(s): return '"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
rows=''.join(' {{'+', '.join(q(x) for x in t[i:i+L])+'}},\n' for i in range(0,len(t),L))
a=src.index('static const AapText kAapTexts[] = {\n')+len('static const AapText kAapTexts[] = {\n')
b=src.index('};\n',a)
src=src[:a]+rows+src[b:]
src=re.sub(r'enum AapLang \{[^}]*\};', 'enum AapLang { AAP_EN = 0, AAP_ES, AAP_DE, AAP_FR, AAP_IT, AAP_NL, AAP_PT, AAP_RU, AAP_PL, AAP_EL, AAP_TR, AAP_HU,\n               AAP_RO, AAP_SV, AAP_AR, AAP_ZH_T, AAP_ZH_S, AAP_JA, AAP_KO, AAP_LANGS };',src)
m='''static int aap_lang_from_cic(int e) {
    switch (e) {
    case 1: return AAP_DE;
    case 2: case 3: return AAP_EN;
    case 4: return AAP_ES;
    case 5: return AAP_IT;
    case 6: return AAP_FR;
    case 7: case 8: return AAP_NL;      /* 7 nl-BE, 8 nl */
    case 9: return AAP_AR;
    case 10: return AAP_ZH_T;
    case 11: return AAP_ZH_S;
    case 12: return AAP_KO;
    case 13: return AAP_JA;
    case 14: return AAP_PT;
    case 15: return AAP_FR;             /* fr-CA */
    case 16: return AAP_ES;             /* es-US */
    case 17: return AAP_RU;
    case 18: return AAP_PL;
    case 19: return AAP_EL;
    case 20: return AAP_TR;
    case 21: return AAP_HU;
    case 22: return AAP_RO;
    case 23: return AAP_SV;
    default: return AAP_EN;
    }
}
static const char* const kAapLangName[AAP_LANGS] = {'''+', '.join(q(x) for x in j['kAapLangName'])+'''};'''
src=re.sub(r"static int aap_lang_from_cic\(int e\) \{.*?\n    \}\n\}", lambda _:m, src, flags=re.S)
src=re.sub(r'static const char\* const kAapStage\[AAP_LANGS\] = \{[^}]*\};', lambda _:'static const char* const kAapStage[AAP_LANGS] = {'+', '.join(q(x) for x in j['kAapStage'])+'};',src)
open(sys.argv[2],'w',encoding='utf-8',newline='').write(src)
