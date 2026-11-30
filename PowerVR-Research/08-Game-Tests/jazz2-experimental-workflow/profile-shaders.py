from pathlib import Path
import subprocess
w=Path('/home/alex/RG35XX/Work/jazz2-powervr')
p=w/'engine/Sources/Jazz2/ContentResolver.cpp'
s=p.read_text().replace('\ufeff','')
p.write_text(s)
marker='\tstd::unique_ptr<Shader> ContentResolver::CompileShader(const char* shaderName, const ShaderCompiler::Program& program, const char* variantName, Shader::Introspection introspection)\n\t{'
assert marker in s
if 'PVR_SHADER_BEGIN' not in s:
    s='#include <ctime>\n'+s
    s=s.replace(marker,marker+'''
        struct PvrShaderTiming {
            const char* name; timespec start{};
            PvrShaderTiming(const char* n):name(n) {
                clock_gettime(CLOCK_MONOTONIC,&start);
                fprintf(stderr,"PVR_SHADER_BEGIN %s\\n",name); fflush(stderr);
            }
            ~PvrShaderTiming() {
                timespec end{}; clock_gettime(CLOCK_MONOTONIC,&end);
                fprintf(stderr,"PVR_SHADER_END %s %.3f s\\n",name,
                    end.tv_sec-start.tv_sec+(end.tv_nsec-start.tv_nsec)*1e-9); fflush(stderr);
            }
        } pvrTiming(shaderName);
''')
    p.write_text(s)
subprocess.run(['bash','/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR/workflow/build-game.sh'],check=True)
