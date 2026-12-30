"""Minimal SPU (Cell Synergistic Processing Unit) opcode table and decoder scaffold.

Opcodes come from the public SPU ISA v1.2. This table is extended incrementally as the
translator grows. SPU instructions are 32-bit big-endian words; the opcode is in the top bits.
"""
FORMS = {
    "rrr": (4, 28), "ri18": (7, 25), "ri16": (9, 23),
    "ri10": (8, 24), "ri8": (10, 22), "ri7": (11, 21), "rr": (11, 21),
}
TABLE = {}
def _add(form, pairs):
    bits, _ = FORMS[form]
    for name, code in pairs.items():
        TABLE.setdefault((code, bits), (name, form))

_add("rr", {
    "stop":0x000,"lnop":0x001,"sync":0x002,"dsync":0x003,"mfspr":0x00c,"rdch":0x00d,"rchcnt":0x00f,
    "sf":0x040,"or":0x041,"bg":0x042,"sfh":0x048,"nor":0x049,"absdb":0x053,"rot":0x058,"rotm":0x059,
    "rotma":0x05a,"shl":0x05b,"roth":0x05c,"rothm":0x05d,"rotmah":0x05e,"shlh":0x05f,
    "a":0x0c0,"and":0x0c1,"cg":0x0c2,"ah":0x0c8,"nand":0x0c9,"avgb":0x0d3,"mtspr":0x10c,"wrch":0x10d,
    "biz":0x128,"binz":0x129,"bihz":0x12a,"bihnz":0x12b,"stopd":0x140,"stqx":0x144,
    "bi":0x1a8,"bisl":0x1a9,"iret":0x1aa,"bisled":0x1ab,"hbr":0x1ac,"gb":0x1b0,"gbh":0x1b1,"gbb":0x1b2,
    "fsm":0x1b4,"fsmh":0x1b5,"fsmb":0x1b6,"frest":0x1b8,"frsqest":0x1b9,"lqx":0x1c4,
    "rotqbybi":0x1cc,"rotqmbybi":0x1cd,"shlqbybi":0x1cf,"cbx":0x1d4,"chx":0x1d5,"cwx":0x1d6,"cdx":0x1d7,
    "rotqbi":0x1d8,"rotqmbi":0x1d9,"shlqbi":0x1db,"rotqby":0x1dc,"rotqmby":0x1dd,"shlqby":0x1df,
    "orx":0x1f0,"cgt":0x240,"xor":0x241,"cgth":0x248,"eqv":0x249,"cgtb":0x250,"sumb":0x253,"hgt":0x258,
    "clz":0x2a5,"xswd":0x2a6,"xshw":0x2ae,"cntb":0x2b4,"xsbh":0x2b6,"clgt":0x2c0,"andc":0x2c1,
    "fcgt":0x2c2,"dfcgt":0x2c3,"fa":0x2c4,"fs":0x2c5,"fm":0x2c6,"clgth":0x2c8,"orc":0x2c9,"fcmgt":0x2ca,
    "dfcmgt":0x2cb,"dfa":0x2cc,"dfs":0x2cd,"dfm":0x2ce,"clgtb":0x2d0,"hlgt":0x2d8,
    "ceq":0x3c0,"mpy":0x3c4,"mpyh":0x3c5,"mpyhh":0x3c6,"mpys":0x3c7,"ceqh":0x3c8,"fcmeq":0x3ca,
    "dfcmeq":0x3cb,"mpyu":0x3cc,"ceqb":0x3d0,"fi":0x3d4,"heq":0x3d8,
    "addx":0x340,"sfx":0x341,"cgx":0x342,"bgx":0x343,"mpyhha":0x346,"mpyhhau":0x34e,
    "dfma":0x35c,"dfms":0x35d,"dfnms":0x35e,"dfnma":0x35f,"fscrrd":0x398,"fesd":0x3b8,"frds":0x3b9,"fscrwr":0x3ba,"dftsv":0x3bf,
})
_add("ri7", {"roti":0x078,"rotmi":0x079,"rotmai":0x07a,"shli":0x07b,"rothi":0x07c,"rothmi":0x07d,"rotmahi":0x07e,"shlhi":0x07f})
_add("ri8", {"cflts":0x1d8,"cfltu":0x1d9,"csflt":0x1da,"cuflt":0x1db})
_add("ri10", {"ori":0x04,"orhi":0x05,"orbi":0x06,"sfi":0x0c,"sfhi":0x0d,"andi":0x14,"andhi":0x15,"andbi":0x16,
              "ai":0x1c,"ahi":0x1d,"stqd":0x24,"lqd":0x34,"xori":0x44,"xorhi":0x45,"xorbi":0x46,
              "cgti":0x4c,"cgthi":0x4d,"cgtbi":0x4e,"hgti":0x4f,"clgti":0x5c,"clgthi":0x5d,"clgtbi":0x5e,"hlgti":0x5f,
              "mpyi":0x74,"mpyui":0x75,"ceqi":0x7c,"ceqhi":0x7d,"ceqbi":0x7e,"heqi":0x7f})
_add("ri16", {"brz":0x040,"stqa":0x041,"brnz":0x042,"brhz":0x044,"brhnz":0x046,"stqr":0x047,
              "bra":0x060,"lqa":0x061,"brasl":0x062,"br":0x064,"fsmbi":0x065,"brsl":0x066,"lqr":0x067,
              "il":0x081,"ilhu":0x082,"ilh":0x083,"iohl":0x0c1})
_add("ri18", {"hbra":0x08,"hbrr":0x09,"ila":0x21})
_add("rrr", {"selb":0x8,"shufb":0xb,"mpya":0xc,"fnms":0xd,"fma":0xe,"fms":0xf})


def sign_extend(value, bits):
    return value - (1 << bits) if (value >> (bits - 1)) & 1 else value


def decode(word, pc):
    """Return (name, form, rt, ra, rb, rc, imm) or None for an unknown encoding."""
    for bits in (4, 7, 9, 8, 10, 11):
        shift = 32 - bits
        entry = TABLE.get((word >> shift, bits))
        if not entry:
            continue
        name, form = entry
        if form == "rrr":
            rt = (word >> 21) & 127; rb = (word >> 14) & 127; ra = (word >> 7) & 127; rc = word & 127
        else:
            rt = word & 127; ra = (word >> 7) & 127; rb = (word >> 14) & 127; rc = 0
        imm = None
        if form == "ri7": imm = sign_extend((word >> 14) & 127, 7)
        elif form == "ri8": imm = sign_extend((word >> 14) & 255, 8)
        elif form == "ri10": imm = sign_extend((word >> 14) & 1023, 10)
        elif form == "ri16": imm = sign_extend(word & 0xffff, 16)
        elif form == "ri18": imm = sign_extend(word & 0x3ffff, 18)
        return (name, form, rt, ra, rb, rc, imm)
    return None
