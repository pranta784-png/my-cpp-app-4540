#include <jni.h>
#include <iostream>
#include <streambuf>
#include <string>

int user_main();

static JavaVM* g_vm = nullptr;
static jobject g_activity = nullptr;
static jmethodID g_appendMethod = nullptr;
static jmethodID g_waitMethod = nullptr;

class AndroidOutBuf : public std::streambuf {
protected:
    int overflow(int c) override {
        if (c != EOF) {
            char ch = static_cast<char>(c);
            sendToJava(std::string(1, ch));
        }
        return c;
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        sendToJava(std::string(s, n));
        return n;
    }
private:
    void sendToJava(const std::string& str) {
        if (!g_vm || !g_activity) return;
        JNIEnv* env = nullptr;
        bool attached = false;
        if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
            g_vm->AttachCurrentThread(&env, nullptr);
            attached = true;
        }
        jstring jstr = env->NewStringUTF(str.c_str());
        env->CallVoidMethod(g_activity, g_appendMethod, jstr);
        env->DeleteLocalRef(jstr);
        if (attached) g_vm->DetachCurrentThread();
    }
};

class AndroidInBuf : public std::streambuf {
private:
    std::string buffer;
protected:
    int underflow() override {
        if (gptr() == egptr()) {
            JNIEnv* env = nullptr;
            bool attached = false;
            if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
                g_vm->AttachCurrentThread(&env, nullptr);
                attached = true;
            }
            jstring jstr = (jstring)env->CallObjectMethod(g_activity, g_waitMethod);
            const char* raw = env->GetStringUTFChars(jstr, nullptr);
            buffer = raw ? raw : "";
            env->ReleaseStringUTFChars(jstr, raw);
            env->DeleteLocalRef(jstr);
            if (attached) g_vm->DetachCurrentThread();

            if (buffer.empty()) return traits_type::eof();
            setg(&buffer[0], &buffer[0], &buffer[0] + buffer.size());
        }
        return traits_type::to_int_type(*gptr());
    }
};

extern "C" JNIEXPORT void JNICALL
Java_com_cpprunner_app_MainActivity_runCpp(JNIEnv* env, jobject thiz) {
    env->GetJavaVM(&g_vm);
    g_activity = env->NewGlobalRef(thiz);
    jclass cls = env->GetObjectClass(thiz);
    g_appendMethod = env->GetMethodID(cls, "appendOutput", "(Ljava/lang/String;)V");
    g_waitMethod = env->GetMethodID(cls, "waitForInput", "()Ljava/lang/String;");

    AndroidOutBuf outBuf;
    AndroidInBuf inBuf;
    std::streambuf* oldCout = std::cout.rdbuf(&outBuf);
    std::streambuf* oldCerr = std::cerr.rdbuf(&outBuf);
    std::streambuf* oldCin  = std::cin.rdbuf(&inBuf);

    user_main();

    std::cout.flush();
    std::cout.rdbuf(oldCout);
    std::cerr.rdbuf(oldCerr);
    std::cin.rdbuf(oldCin);
    env->DeleteGlobalRef(g_activity);
    g_activity = nullptr;
}
