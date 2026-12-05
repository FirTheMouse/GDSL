#pragma once

#include "../util/util.hpp"

inline std::string add_commas(int num) {
    std::string str = std::to_string(num);
    int insert_position = str.length() - 3;
    
    while(insert_position > 0) {
        str.insert(insert_position, ",");
        insert_position -= 3;
    }
    
    return str;
  }
  
  inline void indent_multiline(std::string& str, const std::string& pad) {
    size_t pos = 0;
    while((pos = str.find('\n', pos)) != std::string::npos) {
        str.replace(pos, 1, "\n" + pad);
        pos += pad.length() + 1;
    }
  }

    inline void strip_whitespace(std::string& s) {
        s.erase(std::remove_if(s.begin(), s.end(), [](char c) {
            return c == ' ' || c == '\n' || c == '\r' || c == '\t';
        }), s.end());
    }
  
  inline std::string wrap_str(const std::string& s,const std::string& c) {
    return c+s+c;
  }
  
  inline std::string trim_str(const std::string& s,const char c) {
    if (s.size() >= 2 && s.front() == c && s.back() == c)
        return s.substr(1, s.size() - 2);
    return s; 
  }


    inline std::string pad_str(const std::string& s, uint32_t width) {
        std::string to_return = s;
        while(width>to_return.length()) to_return+=" ";
        return to_return;
    }

    inline std::string center_pad(const std::string& s, uint32_t width) {
        if(s.length() >= width) return s;
        uint32_t total_pad = width - s.length();
        uint32_t left_pad = total_pad / 2;
        uint32_t right_pad = total_pad - left_pad;
        return std::string(left_pad, ' ') + s + std::string(right_pad, ' ');
    }
    inline std::string center_pad_known(const std::string& s, uint32_t s_visible_len, uint32_t width) {
        if(s_visible_len >= width) return s;
        uint32_t total_pad = width - s_visible_len;
        uint32_t left_pad = total_pad / 2;
        uint32_t right_pad = total_pad - left_pad;
        return std::string(left_pad, ' ') + s + std::string(right_pad, ' ');
    }

    inline uint32_t digit_count(uint32_t n) {
        if(n == 0) return 1;
        uint32_t digits = 0;
        while(n > 0) { n /= 10; digits++; }
        return digits;
    }

    inline bool is_str_num(const std::string& tocheck) {for(auto c : tocheck) {if(!std::isdigit(c)) return false;} return true;}

    inline std::string escape_string(const std::string& content, bool compact_spaces = false, list<char> extra_escapes = {}) {
        std::string escaped;
        int space_count = 0;
        for(char c : content) {
            if(compact_spaces) {
                if(c == ' ') {
                    if(space_count==1) {escaped.pop_back(); escaped += "..."; space_count++; continue;}
                    else if(space_count>1) {continue;}
                    else {space_count++;}
                } else {
                    space_count = 0;
                }
            }
            switch(c) {
                case '\n': escaped += "\\n"; break;
                case '\t': escaped += "\\t"; break;
                case '\r': escaped += "\\r"; break;
                case '\\': escaped += "\\\\"; break;
                default:  {
                    if(extra_escapes.has(c)) {
                        escaped += '\\';
                        escaped += c;
                    } else {
                        escaped += c; 
                    }
                    break;
                }
            }
        }
        return escaped;
    }

    inline std::string strip_ansi(const std::string& s) {
        std::string out;
        bool in_escape = false;
        for(int i = 0; i < s.length(); i++) {
            if(s[i] == '\033') { in_escape = true; continue; }
            if(in_escape) {
                if(s[i] == 'm') in_escape = false;
                continue;
            }
            out += s[i];
        }
        return out;
    }
    
    inline std::string html_escape_string(const std::string& content) {
        std::string escaped;
        int space_count = 0;
        for(char c : content) {
            switch(c) {
                case '<': escaped += "&lt;"; break;
                case '>': escaped += "&gt;"; break;
                case '&': escaped += "&amp;"; break;
                case '\'': escaped += "&apos;"; break;
                case '"': escaped+="&quot;"; break;
                default:   escaped += c; break;
            }
        }
        return escaped;
    }
    inline std::string html_unescape_string(const std::string& content) {
        std::string out;
        for(size_t i = 0; i < content.size(); i++) {
            if(content[i] == '&') {
                if(content.compare(i, 4, "&lt;") == 0) {out += '<'; i += 3;}
                else if(content.compare(i, 4, "&gt;") == 0) {out += '>';i += 3;}
                else if(content.compare(i, 5, "&amp;") == 0) {out += '&';i += 4;}
                else if(content.compare(i, 6, "&apos;") == 0) {out += '\'';i += 5;}
                else if(content.compare(i, 6, "&quot;") == 0) {out += '"';i += 5;}
                else if(content.compare(i, 6, "&nbsp;") == 0) {out += ' ';i += 5;}
                else if(content.compare(i, 4, "&at;") == 0) {out += '@'; i += 3;}
                else {out += '&';}
            }
            else {out += content[i];}
        }
        return out;
    }

    inline std::string at_escape_string(const std::string& content) {
        std::string escaped;
        int space_count = 0;
        for(char c : content) {
            switch(c) {
                case '@': escaped += "&at;"; break;
                default: escaped += c; break;
            }
        }
        return escaped;
    }
    inline std::string at_unescape_string(const std::string& content) {
        std::string out;
        for(size_t i = 0; i < content.size(); i++) {
            if(content[i] == '&') {
                if(content.compare(i, 4, "&at;") == 0) {out += '@'; i += 3;}
                else {out += '&';}
            }
            else {out += content[i];}
        }
        return out;
    }

    inline std::string color_of_string(const std::string& str) {
        uint32_t hash = 0;
        for (char c : str) {
            hash = (hash << 5) - hash + (uint8_t)c;
        }
        
        float h = (hash % 360) / 360.0f;
        float s = 0.65f;
        float l = 0.45f;
        
        auto hue2rgb = [](float p, float q, float t) {
            if (t < 0) t += 1;
            if (t > 1) t -= 1;
            if (t < 1.0f/6) return p + (q-p) * 6 * t;
            if (t < 1.0f/2) return q;
            if (t < 2.0f/3) return p + (q-p) * (2.0f/3 - t) * 6;
            return p;
        };
        
        float q = l < 0.5f ? l * (1 + s) : l + s - l * s;
        float p = 2 * l - q;
        
        int r = (int)(hue2rgb(p, q, h + 1.0f/3) * 255);
        int g = (int)(hue2rgb(p, q, h) * 255);
        int b = (int)(hue2rgb(p, q, h - 1.0f/3) * 255);
        
        char buf[32];
        snprintf(buf, sizeof(buf), "rgb(%d,%d,%d)", r, g, b);
        return std::string(buf);
    }

    inline std::string color_string(const std::string& str) {
        uint32_t hash = 0;
        for (char c : str) {
            hash = (hash << 5) - hash + (uint8_t)c;
        }
        
        float h = (hash % 360) / 360.0f;
        float s = 0.65f;
        float l = 0.45f;
        
        auto hue2rgb = [](float p, float q, float t) {
            if (t < 0) t += 1;
            if (t > 1) t -= 1;
            if (t < 1.0f/6) return p + (q-p) * 6 * t;
            if (t < 1.0f/2) return q;
            if (t < 2.0f/3) return p + (q-p) * (2.0f/3 - t) * 6;
            return p;
        };
        
        float q = l < 0.5f ? l * (1 + s) : l + s - l * s;
        float p = 2 * l - q;
        
        int r = (int)(hue2rgb(p, q, h + 1.0f/3) * 255);
        int g = (int)(hue2rgb(p, q, h) * 255);
        int b = (int)(hue2rgb(p, q, h - 1.0f/3) * 255);
        
        return  rgb(str,r,g,b);
    }


    inline std::string ansi_to_html(const std::string& input) {
        static const char* names[8] = {"black","red","green","yellow","blue","magenta","cyan","white"};
        struct Color {
            int kind = 0;   // 0 = default, 1 = named (idx 0-15), 2 = rgb
            int idx = 0;
            int src = -1;   // 256-colour index this rgb came from, or -1
            int r = 0, g = 0, b = 0;
            bool operator==(const Color& o) const {
                return kind==o.kind && idx==o.idx && src==o.src && r==o.r && g==o.g && b==o.b;
            }
        };
        struct Style {
            Color fg, bg;
            bool bold = false, italic = false, underline = false;
            bool plain() const { return fg.kind==0 && bg.kind==0 && !bold && !italic && !underline; }
        };

        auto set_256 = [](Color& c, int n) {
            if(n < 0 || n > 255) return;
            if(n < 16) { c.kind = 1; c.idx = n; return; }
            c.kind = 2; c.src = n;
            if(n < 232) {
                static const int lv[6] = {0,95,135,175,215,255};
                n -= 16;
                c.r = lv[n/36]; c.g = lv[(n/6)%6]; c.b = lv[n%6];
            } else {
                int v = 8 + 10*(n-232);
                c.r = c.g = c.b = v;
            }
        };
        auto named_class = [&](const Color& c, bool bg) {
            std::string s = bg ? "ER_bg_" : "ER_";
            if(c.idx < 8) return s + names[c.idx];
            return s + "bright_" + names[c.idx-8];
        };

        std::string out, run;
        Style style;

        auto flush = [&]() {
            if(run.empty()) return;
            std::string text = html_escape_string(run);
            run.clear();
            if(style.plain()) { out += text; return; }
            std::string cls, css;
            auto addcls = [&](const std::string& c) { if(!cls.empty()) cls += " "; cls += c; };
            if(style.bold) addcls("ER_bold");
            if(style.italic) addcls("ER_italic");
            if(style.underline) addcls("ER_underline");
            if(style.fg.kind == 1) addcls(named_class(style.fg,false));
            else if(style.fg.kind == 2) {
                if(style.fg.src >= 0) addcls("ER_c"+std::to_string(style.fg.src));
                css += "color:rgb("+std::to_string(style.fg.r)+","+std::to_string(style.fg.g)+","+std::to_string(style.fg.b)+");";
            }
            if(style.bg.kind == 1) addcls(named_class(style.bg,true));
            else if(style.bg.kind == 2) {
                if(style.bg.src >= 0) addcls("ER_bgc"+std::to_string(style.bg.src));
                css += "background:rgb("+std::to_string(style.bg.r)+","+std::to_string(style.bg.g)+","+std::to_string(style.bg.b)+");";
            }
            out += "<span";
            if(!cls.empty()) out += " class='"+cls+"'";
            if(!css.empty()) out += " style='"+css+"'";
            out += ">"+text+"</span>";
        };

        for(size_t i = 0; i < input.size(); i++) {
            char c = input[i];
            if(c != '\033') { run += c; continue; }
            if(i+1 >= input.size() || input[i+1] != '[') continue; // lone ESC: drop it

            size_t j = i+2;
            std::vector<int> params;
            int cur = -1;
            while(j < input.size() && (unsigned char)input[j] >= 0x20 && (unsigned char)input[j] < 0x40) {
                char d = input[j];
                if(d == ';') { params.push_back(cur<0 ? 0 : cur); cur = -1; }
                else if(d >= '0' && d <= '9') { if(cur < 100000) cur = (cur<0 ? 0 : cur)*10 + (d-'0'); }
                j++;
            }
            if(j >= input.size()) break; // unterminated sequence at end
            params.push_back(cur<0 ? 0 : cur);
            unsigned char fin = input[j];
            if(fin < 0x40 || fin > 0x7E) { i = j-1; continue; } // malformed, resume at the offending byte
            i = j;
            if(fin != 'm') continue; // not a colour/style code, ignore

            flush();
            for(size_t k = 0; k < params.size(); k++) {
                int p = params[k];
                if(p == 0) style = Style();
                else if(p == 1) style.bold = true;
                else if(p == 3) style.italic = true;
                else if(p == 4) style.underline = true;
                else if(p == 22) style.bold = false;
                else if(p == 23) style.italic = false;
                else if(p == 24) style.underline = false;
                else if(p >= 30 && p <= 37) { style.fg.kind = 1; style.fg.idx = p-30; }
                else if(p == 39) style.fg = Color();
                else if(p >= 40 && p <= 47) { style.bg.kind = 1; style.bg.idx = p-40; }
                else if(p == 49) style.bg = Color();
                else if(p >= 90 && p <= 97) { style.fg.kind = 1; style.fg.idx = p-90+8; }
                else if(p >= 100 && p <= 107) { style.bg.kind = 1; style.bg.idx = p-100+8; }
                else if(p == 38 || p == 48) {
                    Color& target = (p == 38) ? style.fg : style.bg;
                    if(k+2 < params.size() && params[k+1] == 5) { set_256(target, params[k+2]); k += 2; }
                    else if(k+4 < params.size() && params[k+1] == 2) {
                        target.kind = 2; target.src = -1; target.r = params[k+2]; target.g = params[k+3]; target.b = params[k+4]; k += 4;
                    }
                }
            }
        }
        flush();
        return out;
    }
  
namespace sgen {
    struct namebase {
        namebase() {}
        explicit namebase(const list<list<std::string>>& _opts) : opts(_opts) {}
        explicit namebase(const std::string& seed) {
            list<std::string> lines = split_str(seed,',');
            for(const auto& l : lines) {
                opts << split_str(l,'|');
            }
        }
        list<list<std::string>> opts;
    };

    const namebase STANDARD("Ja|Be|Ma|Cer|Le,ck|de|ly|th|ch|un|el");
    const namebase TRUE_RANDOM("a|A|b|B|c|C|d|D|e|E|f|F|g|G|h|H|i|I|j|J|k|K|l|L|m|M|n|N|o|O|p|P|q|Q|r|R|s|S|t|T|u|U|v|V|w|W|x|X|y|Y|z|Z|0|1|2|3|4|5|6|7|8|9|_|+|-|*|/|=|<|>|!|&|^|.|,|:|;|(|)|[|]|{|}|\"|#|@|~|`|\\");
    const namebase RANDOM(
        "A|a|B|b|C|c|D|d|E|e|F|f|G|g|H|h|I|i|J|j|K|k|L|l|M|m|N|n|O|o|P|p|Q|q|R|r|S|s|T|t|U|u|V|v|W|w|Y|y|X|x|Z|z,"
        "A|a|B|b|C|c|D|d|E|e|F|f|G|g|H|h|I|i|J|j|K|k|L|l|M|m|N|n|O|o|P|p|Q|q|R|r|S|s|T|t|U|u|V|v|W|w|Y|y|X|x|Z|z,"
        "A|a|B|b|C|c|D|d|E|e|F|f|G|g|H|h|I|i|J|j|K|k|L|l|M|m|N|n|O|o|P|p|Q|q|R|r|S|s|T|t|U|u|V|v|W|w|Y|y|X|x|Z|z,"
        "A|a|B|b|C|c|D|d|E|e|F|f|G|g|H|h|I|i|J|j|K|k|L|l|M|m|N|n|O|o|P|p|Q|q|R|r|S|s|T|t|U|u|V|v|W|w|Y|y|X|x|Z|z");
    const namebase AVAL_WEST_TAMOR_FIRST(
        "Bu|Ahm|He|Ol|Mo|In|Bir|Ba|Tu," 
        "|||||||||||||||||||ha|ck|a|ch," 
        "el|ba|ak|ael|he|med");

    const namebase AVAL_CENTRAL_FIRST_MALE(
        "Al|Ed|Da|Ro|Wil|Tho|Hen|Mar|Reg|Cla|Luc|Aug,"  
        "||||||||||||an|ar|er|or|ald|ric|vid|lan|den|bert|tor|mon,"
        "us|d|n|rt|mer|son|ard|ton|las|ius|mond|iel");

    const namebase AVAL_WESTERN_FIRST_MALE(
        "Jo|Al|Con|Se|Sok|Va|Wel|Eg," 
        "|||||||||rgo|ra|ell|ber,"
        "der|us|ard|rk|on|th|n|l|vid");

    const namebase AVAL_CENTRAL_FIRST_FEMALE(
        "My|Al|Se|Ma|Eg|Cha|Sha|Tha," 
        "|||||ri|ex|il,"
        "|||na|der|ra|us|da|na|et");
    const namebase AVAL_CENTRAL_LAST(
        "Copper|Silver|Iron|Wood|High|Low|Swift|Old|New|Red|White|Black|Green|Blue|Yellow," 
        "paw|tail|fang|talon|wing|feather|river|hill|heart|claw|hall");

    inline std::string randsgen(const namebase& g) {
        std::string result;
        for(const auto& s : g.opts) 
            result.append(s.rand());
        return result;
    }
    
    inline std::string randsgen(const std::string& line) {
        list<std::string> lines = split_str(line,',');
        std::string result;
        for(const auto& l : lines) {
            list<std::string> sub = split_str(l,'|');
            std::string app = sub.rand();
            result.append(app);
        }
        return result;
    }
}

inline std::string rands() {
    return sgen::randsgen(sgen::TRUE_RANDOM);
}

