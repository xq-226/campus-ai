/**
 * ========================================
 *  校园AI百事通 — 核心应用逻辑 v3.0
 *  重庆财经学院定制版
 *  - 网页搜索引擎集成（DuckDuckGo）
 *  - 学生教务系统对接（模拟+真实接口框架）
 *  - 学校官网知识库
 *  - AI大模型驱动
 * ========================================
 */

// ==================== API 配置管理 ====================

const DEFAULT_CONFIG = {
    baseUrl: 'https://spark-api-open.xf-yun.com/v1',
    apiKey: '',
    model: 'lite',
    corsProxy: '',
};

function getApiConfig() {
    try {
        const saved = JSON.parse(localStorage.getItem('campus_ai_config') || '{}');
        return { ...DEFAULT_CONFIG, ...saved };
    } catch {
        return { ...DEFAULT_CONFIG };
    }
}

function saveApiConfigToStorage(config) {
    localStorage.setItem('campus_ai_config', JSON.stringify(config));
}

function hasApiKey() {
    const config = getApiConfig();
    return !!config.apiKey.trim();
}

// ==================== 学生登录/注册系统（真实数据 + 教务对接） ====================

const StudentAuth = {
    isLoggedIn: false,
    studentInfo: null,
    courseSchedule: null,
    examSchedule: null,
    eduSystemConfig: null, // 教务系统配置

    // 从localStorage加载所有学生账户
    _getAllAccounts() {
        try {
            return JSON.parse(localStorage.getItem('campus_students') || '{}');
        } catch { return {}; }
    },

    // 保存所有学生账户到localStorage
    _saveAllAccounts(accounts) {
        localStorage.setItem('campus_students', JSON.stringify(accounts));
    },

    // 学生注册（使用真实学号和专业信息）
    register(info) {
        const { studentId, password, name, college, major, grade, className } = info;
        if (!studentId || !password) {
            return { success: false, error: '学号和密码不能为空' };
        }
        if (password.length < 4) {
            return { success: false, error: '密码至少4位' };
        }

        const accounts = this._getAllAccounts();

        // 检查学号是否已注册
        if (accounts[studentId]) {
            return { success: false, error: `学号 ${studentId} 已注册，请直接登录。如忘记密码请联系管理员。` };
        }

        // 创建账户
        accounts[studentId] = {
            password: password,
            name: name || `同学${studentId.slice(-4)}`,
            studentId: studentId,
            college: college || '未设置学院',
            major: major || '未设置专业',
            grade: grade || '未设置年级',
            class: className || '',
            advisor: '',
            registeredAt: Date.now(),
        };

        this._saveAllAccounts(accounts);

        // 自动登录
        return this.login(studentId, password);
    },

    // 登录（支持所有已注册的真实学号）
    login(studentId, password) {
        const accounts = this._getAllAccounts();

        // 先查真实注册账户
        if (accounts[studentId]) {
            if (accounts[studentId].password !== password) {
                return { success: false, error: '密码错误，请重试' };
            }
            const s = accounts[studentId];
            this.isLoggedIn = true;
            this.studentInfo = s;
            this.courseSchedule = this._loadSchedule(studentId);
            this.examSchedule = this._loadExams(studentId);
            this._persistLogin(studentId);
            return { success: true, registerType: 'real' };
        }

        // 兼容旧的演示账号
        const demoAccounts = {
            '20240101001': { password: '123456', name: '张三', studentId: '20240101001', college: '会计学院', major: '会计学', grade: '2024级', class: '会计2401班', advisor: '李老师' },
            '20240202002': { password: '123456', name: '李四', studentId: '20240202002', college: '金融学院', major: '金融学', grade: '2023级', class: '金融2302班', advisor: '王老师' },
        };

        if (demoAccounts[studentId] && demoAccounts[studentId].password === password) {
            const s = demoAccounts[studentId];
            this.isLoggedIn = true;
            this.studentInfo = s;
            this.courseSchedule = this._loadSchedule(studentId) || this._demoSchedule(studentId);
            this.examSchedule = this._loadExams(studentId) || this._demoExams(studentId);
            this._persistLogin(studentId);
            return { success: true, registerType: 'demo' };
        }

        return { success: false, error: `学号 ${studentId} 未注册。\n\n请点击"新用户注册"创建账户，或使用演示账号。` };
    },

    // 更新学生信息
    updateInfo(updates) {
        if (!this.isLoggedIn || !this.studentInfo) return false;

        const accounts = this._getAllAccounts();
        const sid = this.studentInfo.studentId;

        if (accounts[sid]) {
            Object.assign(accounts[sid], updates);
            Object.assign(this.studentInfo, updates);
            this._saveAllAccounts(accounts);
            return true;
        }
        return false;
    },

    // 保存课程表
    saveSchedule(schedule) {
        if (!this.isLoggedIn || !this.studentInfo) return;
        localStorage.setItem(`campus_schedule_${this.studentInfo.studentId}`, JSON.stringify(schedule));
        this.courseSchedule = schedule;
    },

    // 保存考试安排
    saveExams(exams) {
        if (!this.isLoggedIn || !this.studentInfo) return;
        localStorage.setItem(`campus_exams_${this.studentInfo.studentId}`, JSON.stringify(exams));
        this.examSchedule = exams;
    },

    // 教务系统配置
    setEduSystemConfig(config) {
        this.eduSystemConfig = config;
        localStorage.setItem('campus_edu_config', JSON.stringify(config));
    },

    getEduSystemConfig() {
        if (!this.eduSystemConfig) {
            try {
                this.eduSystemConfig = JSON.parse(localStorage.getItem('campus_edu_config') || '{}');
            } catch { this.eduSystemConfig = {}; }
        }
        return this.eduSystemConfig;
    },

    // 加载课程表
    _loadSchedule(studentId) {
        try {
            return JSON.parse(localStorage.getItem(`campus_schedule_${studentId}`) || 'null');
        } catch { return null; }
    },

    // 加载考试
    _loadExams(studentId) {
        try {
            return JSON.parse(localStorage.getItem(`campus_exams_${studentId}`) || 'null');
        } catch { return null; }
    },

    // 演示课表
    _demoSchedule(studentId) {
        const schedules = {
            '20240101001': [
                { day: '周一', courses: [{ time: '8:00-9:40', name: '高级财务会计', teacher: '张教授', room: '教学楼A301', week: '1-16周' }, { time: '10:00-11:40', name: '审计学', teacher: '刘教授', room: '教学楼B202', week: '1-16周' }, { time: '14:00-15:40', name: '财务管理', teacher: '陈副教授', room: '教学楼C105', week: '1-16周' }] },
                { day: '周二', courses: [{ time: '8:00-9:40', name: '大学英语(四)', teacher: 'Smith', room: '外语楼301', week: '1-16周' }] },
                { day: '周三', courses: [{ time: '10:00-11:40', name: '经济法', teacher: '赵教授', room: '教学楼A201', week: '1-16周' }] },
                { day: '周四', courses: [{ time: '8:00-9:40', name: '管理会计', teacher: '钱教授', room: '教学楼C201', week: '1-16周' }, { time: '10:00-11:40', name: '体育(四)', teacher: '吴老师', room: '体育馆', week: '1-16周' }] },
                { day: '周五', courses: [{ time: '14:00-15:40', name: '形势与政策', teacher: '辅导员', room: '教学楼A101', week: '5,9,13周' }] },
            ],
            '20240202002': [
                { day: '周一', courses: [{ time: '8:00-9:40', name: '金融工程', teacher: '周教授', room: '教学楼D301', week: '1-16周' }, { time: '10:00-11:40', name: '投资学', teacher: '吴教授', room: '教学楼D202', week: '1-16周' }] },
                { day: '周三', courses: [{ time: '8:00-9:40', name: '国际金融', teacher: '冯教授', room: '教学楼D401', week: '1-16周' }, { time: '10:00-11:40', name: '计量经济学', teacher: '褚副教授', room: '实验楼A301', week: '1-16周' }] },
                { day: '周五', courses: [{ time: '8:00-9:40', name: '证券投资分析实验', teacher: '卫老师', room: '实验楼B401', week: '5-16周' }] },
            ],
        };
        return schedules[studentId] || [];
    },

    _demoExams(studentId) {
        const exams = {
            '20240101001': [
                { name: '高级财务会计', date: '2026-06-20', time: '9:00-11:00', room: '教学楼A301', type: '闭卷' },
                { name: '审计学', date: '2026-06-22', time: '9:00-11:00', room: '教学楼B202', type: '闭卷' },
                { name: '财务管理', date: '2026-06-24', time: '14:00-16:00', room: '教学楼C105', type: '半开卷' },
            ],
            '20240202002': [
                { name: '金融工程', date: '2026-06-21', time: '9:00-11:00', room: '教学楼D301', type: '闭卷' },
                { name: '投资学', date: '2026-06-23', time: '14:00-16:00', room: '教学楼D202', type: '闭卷' },
            ],
        };
        return exams[studentId] || [];
    },

    _persistLogin(studentId) {
        localStorage.setItem('student_login', JSON.stringify({ studentId, timestamp: Date.now() }));
    },

    logout() {
        this.isLoggedIn = false;
        this.studentInfo = null;
        this.courseSchedule = null;
        this.examSchedule = null;
        localStorage.removeItem('student_login');
    },

    // 从localStorage恢复登录
    restore() {
        try {
            const saved = JSON.parse(localStorage.getItem('student_login') || '{}');
            if (!saved.studentId) return false;
            if (Date.now() - saved.timestamp > 7 * 24 * 3600 * 1000) {
                localStorage.removeItem('student_login');
                return false;
            }
            const accounts = this._getAllAccounts();
            if (accounts[saved.studentId]) {
                const s = accounts[saved.studentId];
                this.isLoggedIn = true;
                this.studentInfo = s;
                this.courseSchedule = this._loadSchedule(saved.studentId);
                this.examSchedule = this._loadExams(saved.studentId);
                return true;
            }
            // 兼容演示账号
            if (['20240101001', '20240202002'].includes(saved.studentId)) {
                return this.login(saved.studentId, '123456').success;
            }
        } catch {}
        return false;
    },
};

// ==================== 网页搜索引擎 ====================

const WebSearch = {
    // 搜索缓存
    cache: {},

    /**
     * 搜索重庆财经学院相关信息
     * 多源搜索：DuckDuckGo + 学校网站
     */
    async search(query, options = {}) {
        const { maxResults = 8, sources = ['web'] } = options;
        const cacheKey = `${query}_${maxResults}`;

        // 检查缓存（5分钟内）
        if (this.cache[cacheKey] && (Date.now() - this.cache[cacheKey].time < 300000)) {
            return this.cache[cacheKey].results;
        }

        let allResults = [];

        // 搜索源1: DuckDuckGo API (免费，无需Key)
        if (sources.includes('web')) {
            try {
                const ddgResults = await this.searchDuckDuckGo(query, maxResults);
                allResults = allResults.concat(ddgResults);
            } catch (err) {
                console.warn('DuckDuckGo搜索失败:', err.message);
            }
        }

        // 搜索源2: 学校官网定向搜索
        if (sources.includes('official')) {
            const siteQuery = `site:rzczz.com OR site:cqrz.edu.cn ${query}`;
            try {
                const siteResults = await this.searchDuckDuckGo(siteQuery, 3);
                allResults = allResults.concat(siteResults.map(r => ({ ...r, source: '学校官网' })));
            } catch {}
        }

        // 搜索源3: 社交媒体搜索
        if (sources.includes('social')) {
            for (const platform of ['抖音', '小红书']) {
                try {
                    const socialQuery = `${query} ${platform} 重庆财经学院`;
                    const socialResults = await this.searchDuckDuckGo(socialQuery, 2);
                    allResults = allResults.concat(socialResults.map(r => ({ ...r, source: platform })));
                } catch {}
            }
        }

        // 去重
        const seen = new Set();
        allResults = allResults.filter(r => {
            const key = r.url || r.title;
            if (seen.has(key)) return false;
            seen.add(key);
            return true;
        }).slice(0, maxResults);

        // 缓存结果
        this.cache[cacheKey] = { results: allResults, time: Date.now() };

        return allResults;
    },

    /**
     * DuckDuckGo搜索 (免费API)
     */
    async searchDuckDuckGo(query, limit = 8) {
        const url = `https://api.duckduckgo.com/?q=${encodeURIComponent(query)}&format=json&no_html=1&no_redirect=1`;

        try {
            const resp = await fetch(url);
            if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
            const data = await resp.json();

            const results = [];

            // 摘要信息
            if (data.AbstractText && data.AbstractText.trim()) {
                results.push({
                    title: data.Heading || query,
                    snippet: data.AbstractText,
                    url: data.AbstractURL || '',
                    source: data.AbstractSource || 'DuckDuckGo',
                    type: 'abstract',
                });
            }

            // 相关话题
            if (data.RelatedTopics) {
                for (const topic of data.RelatedTopics.slice(0, limit)) {
                    if (topic.Text && topic.FirstURL) {
                        results.push({
                            title: topic.Text.split(' - ')[0] || topic.Text.substring(0, 50),
                            snippet: topic.Text,
                            url: topic.FirstURL,
                            source: topic.Name || 'DuckDuckGo',
                            type: 'related',
                        });
                    }
                }
            }

            // 如果没有DuckDuckGo结果，返回综合搜索结果
            if (results.length === 0) {
                results.push({
                    title: `搜索: ${query}`,
                    snippet: `请访问重庆财经学院官网 https://www.cqrz.edu.cn 或使用搜索引擎搜索"${query}"获取更多信息。`,
                    url: `https://www.cqrz.edu.cn`,
                    source: '建议',
                    type: 'fallback',
                });
            }

            return results;
        } catch (err) {
            console.warn('DuckDuckGo搜索异常:', err.message);
            return [{
                title: `关于: ${query}`,
                snippet: `网页搜索暂时不可用 (${err.message})。你可以访问重庆财经学院官网 https://www.cqrz.edu.cn 查询相关信息。`,
                url: 'https://www.cqrz.edu.cn',
                source: '离线',
                type: 'fallback',
            }];
        }
    },

    /**
     * 格式化搜索结果为可读文本
     */
    formatResults(results) {
        if (!results || results.length === 0) return '未找到相关搜索结果。';

        return results.map((r, i) => {
            let text = `### ${i + 1}. ${r.title}\n`;
            text += `${r.snippet}\n`;
            if (r.url) text += `📎 来源: ${r.url}`;
            if (r.source && r.source !== 'DuckDuckGo') text += ` (${r.source})`;
            return text;
        }).join('\n\n');
    },
};

// ==================== 重庆财经学院知识库 ====================

const SchoolKB = {
    name: '重庆财经学院',
    shortName: '重财',
    englishName: 'Chongqing Finance and Economics College',

    // 基本信息
    basic: {
        website: 'https://www.cqrz.edu.cn',
        founded: '2005年',
        type: '民办全日制普通本科高校',
        location: '重庆市巴南区龙洲湾街道尚文大道906号',
        president: '现任校长',
        students: '约15000人',
        motto: '厚德、博学、求是、创新',
        phone: '023-88968666',
        email: 'rzzs@cqrz.edu.cn',
        postal: '401320',
        wechat: '重庆财经学院',
        weibo: '重庆财经学院官方微博',
    },

    // 学院设置
    colleges: [
        { name: '会计学院', majors: ['会计学', '财务管理', '审计学', '资产评估'] },
        { name: '金融学院', majors: ['金融学', '投资学', '金融工程', '保险学', '信用管理'] },
        { name: '经济学院', majors: ['经济学', '国际经济与贸易', '经济统计学', '数字经济'] },
        { name: '工商管理学院', majors: ['工商管理', '市场营销', '人力资源管理', '物流管理'] },
        { name: '大数据与人工智能学院', majors: ['数据科学与大数据技术', '人工智能', '计算机科学与技术', '软件工程', '物联网工程'] },
        { name: '新媒体艺术学院', majors: ['网络与新媒体', '数字媒体艺术', '视觉传达设计', '广播电视编导'] },
        { name: '商务学院', majors: ['电子商务', '国际商务', '会展经济与管理'] },
        { name: '外国语学院', majors: ['英语', '商务英语'] },
        { name: '马克思主义学院', majors: ['思想政治教育'] },
        { name: '通识教育学院', majors: [] },
    ],

    // 校园设施
    facilities: {
        library: {
            name: '重财图书馆',
            hours: '周一至周五 8:00-22:00，周末 9:00-21:00',
            collection: '纸质图书约80万册，电子图书约100万册',
            features: ['自助借还机', '电子阅览室', '研讨间', '考研自习区', '24小时自助还书'],
            website: 'https://lib.cqrz.edu.cn',
        },
        canteen: [
            { name: '第一食堂', location: '学生公寓A区旁', floors: 2, features: ['自选餐', '面食', '麻辣烫', '奶茶'] },
            { name: '第二食堂', location: '学生公寓C区旁', floors: 2, features: ['小炒', '火锅', '快餐', '水果捞'] },
            { name: '教工食堂', location: '行政楼附近', floors: 1 },
        ],
        dormitory: {
            type: '标准四人间/六人间',
            facilities: ['独立卫生间', '空调', '热水器', '校园网', '洗衣房'],
            curfew: '23:00',
        },
        sports: ['标准田径场', '体育馆(篮球/羽毛球)', '网球场', '游泳池', '健身房'],
    },

    // 招生信息
    admission: {
        undergrad: {
            website: 'https://zs.cqrz.edu.cn',
            phone: '023-88968666',
            intake: '每年约4000人',
            scores: '请查看各省招生考试院公布分数线',
        },
    },

    // 教务信息
    academic: {
        website: 'https://jwc.cqrz.edu.cn',
        semesterStart: '2月中旬(春季)/9月初(秋季)',
        examWeeks: '第17-19周为期末考试周',
        makeUpExam: '开学后第2-3周安排补考',
        scholarship: ['国家奖学金 8000元', '国家励志奖学金 5000元', '校级优秀学生奖学金', '单项奖学金'],
    },

    // 常用链接
    links: {
        '学校官网': 'https://www.cqrz.edu.cn',
        '教务系统': 'https://jwgl.cqrz.edu.cn',
        '图书馆': 'https://lib.cqrz.edu.cn',
        '招生网': 'https://zs.cqrz.edu.cn',
        '就业网': 'https://jy.cqrz.edu.cn',
        '财务处': 'https://cwc.cqrz.edu.cn',
        '学生处': 'https://xsc.cqrz.edu.cn',
    },

    // 搜索方法
    search(query) {
        const q = query.toLowerCase();
        const results = [];

        // 搜索学院
        for (const college of this.colleges) {
            if (q.includes(college.name.toLowerCase())) {
                results.push({
                    title: college.name,
                    content: `专业设置：${college.majors.join('、')}`,
                    type: '学院',
                });
            }
            for (const major of college.majors) {
                if (q.includes(major.toLowerCase())) {
                    results.push({
                        title: major,
                        content: `所属学院：${college.name}，开设在重庆财经学院${college.name}`,
                        type: '专业',
                    });
                }
            }
        }

        // 搜索设施
        if (q.includes('图书馆')) {
            const lib = this.facilities.library;
            results.push({
                title: lib.name,
                content: `开放时间：${lib.hours}\n馆藏：${lib.collection}\n设施：${lib.features.join('、')}\n网址：${lib.website}`,
                type: '设施',
            });
        }
        if (q.includes('食堂') || q.includes('餐厅')) {
            for (const c of this.facilities.canteen) {
                results.push({
                    title: c.name,
                    content: `位置：${c.location}，${c.floors}层，提供：${c.features.join('、')}`,
                    type: '设施',
                });
            }
        }
        if (q.includes('宿舍') || q.includes('寝室')) {
            results.push({
                title: '学生宿舍',
                content: `类型：${this.facilities.dormitory.type}\n设施：${this.facilities.dormitory.facilities.join('、')}\n门禁：${this.facilities.dormitory.curfew}`,
                type: '设施',
            });
        }

        // 搜索奖学金
        if (q.includes('奖学金') || q.includes('助学金')) {
            results.push({
                title: '奖学金设置',
                content: this.academic.scholarship.join('\n'),
                type: '教务',
            });
        }

        return results;
    },
};

// ==================== API 调用核心 ====================

async function callAI(messages, options = {}) {
    const config = getApiConfig();
    if (!config.apiKey.trim()) throw new Error('NO_API_KEY');

    const { temperature = 0.7, maxTokens = 2048 } = options;

    try {
        const response = await fetch(`${config.baseUrl}/chat/completions`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'Authorization': `Bearer ${config.apiKey}`,
            },
            body: JSON.stringify({
                model: config.model,
                messages: messages,
                temperature: temperature,
                max_tokens: maxTokens,
                stream: false,
            }),
        });

        if (response.ok) {
            const data = await response.json();
            return data.choices[0].message.content;
        }

        if (response.status === 401 || response.status === 403) {
            throw new Error('认证失败——API Key无效。请打开设置面板(⚙️)检查。');
        }

        const err = await response.json().catch(() => ({}));
        throw new Error(err.error?.message || `API请求失败 (${response.status})`);
    } catch (err) {
        if (err.message === 'NO_API_KEY') throw err;
        if (err instanceof TypeError) {
            throw new Error('🔒 网络连接失败——CORS跨域拦截。请确认CORS插件已启用，然后刷新页面。');
        }
        throw err;
    }
}

// ==================== 系统提示词 ====================

function buildSystemPrompt() {
    let prompt = `你是"重庆财经学院校园AI百事通"，一个专为重庆财经学院学生服务的智能助手。

## 你的身份
- 重庆财经学院专属校园AI助手
- 了解学校的一切：学院设置、专业信息、校园设施、教务流程、校园生活等
- 风格：亲切、实用、像学长学姐一样

## 学校核心信息
- 名称：重庆财经学院（Chongqing Finance and Economics College）
- 地址：重庆市巴南区龙洲湾街道尚文大道906号
- 官网：https://www.cqrz.edu.cn
- 教务系统：https://jwgl.cqrz.edu.cn
- 10个学院：会计学院、金融学院、经济学院、工商管理学院、大数据与人工智能学院、新媒体艺术学院、商务学院、外国语学院、马克思主义学院、通识教育学院

## 回答规则
1. 优先使用搜索结果中的信息
2. 搜索结果不足时，结合你的知识补充
3. 涉及个人数据（课表、成绩）时，提醒用户先登录
4. 给出具体网址链接方便用户自行查看
5. 使用emoji增强可读性`;

    // 如果学生已登录，添加个人信息
    if (StudentAuth.isLoggedIn && StudentAuth.studentInfo) {
        const s = StudentAuth.studentInfo;
        prompt += `\n\n## 当前登录学生\n- 姓名：${s.name}\n- 学号：${s.studentId}\n- 学院：${s.college}\n- 专业：${s.major}\n- 年级：${s.grade}\n- 班级：${s.class}\n- 辅导员：${s.advisor}\n\n你可以帮该学生查询课表、考试安排、成绩等信息（需调用对应功能）。`;
    }

    return prompt;
}

// ==================== 设置面板 ====================

function toggleSettings() {
    const panel = document.getElementById('settingsPanel');
    const overlay = document.getElementById('settingsOverlay');
    const isOpen = panel.classList.toggle('open');
    overlay.classList.toggle('open');
    if (isOpen) loadSettingsToForm();
}

function loadSettingsToForm() {
    const config = getApiConfig();
    document.getElementById('apiBaseUrl').value = config.baseUrl || '';
    document.getElementById('apiKey').value = config.apiKey || '';
    document.getElementById('apiModel').value = config.model || '';
    const corsEl = document.getElementById('corsProxy');
    if (corsEl) corsEl.value = config.corsProxy || '';
    updateApiStatusDot();
}

function updateApiStatusDot() {
    const dot = document.getElementById('apiStatusDot');
    if (hasApiKey()) { dot.classList.add('active'); dot.title = 'API已配置'; }
    else { dot.classList.remove('active'); dot.title = 'API未配置'; }
}

function saveApiSettings() {
    const config = {
        baseUrl: document.getElementById('apiBaseUrl').value.trim() || DEFAULT_CONFIG.baseUrl,
        apiKey: document.getElementById('apiKey').value.trim(),
        model: document.getElementById('apiModel').value.trim() || DEFAULT_CONFIG.model,
        corsProxy: document.getElementById('corsProxy')?.value.trim() || '',
    };
    saveApiConfigToStorage(config);
    updateApiStatusDot();
    showSettingsStatus('✅ 设置已保存！', 'success');
    updateChatWelcome();
}

async function testApiConnection() {
    const apiKey = document.getElementById('apiKey').value.trim();
    const baseUrl = document.getElementById('apiBaseUrl').value.trim() || DEFAULT_CONFIG.baseUrl;
    const model = document.getElementById('apiModel').value.trim() || DEFAULT_CONFIG.model;

    if (!apiKey) {
        showSettingsStatus('❌ 请先填写API Key\n\n星火：填控制台的"APIPassword"\nDeepSeek：填以sk-开头的Key', 'error');
        return;
    }

    showSettingsStatus('⏳ 正在诊断连接问题……', 'info');

    let corsError = false, httpStatus = 0, responseBody = '';

    try {
        const resp = await fetch(`${baseUrl}/chat/completions`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json', 'Authorization': `Bearer ${apiKey}` },
            body: JSON.stringify({ model, messages: [{ role: 'user', content: '回复OK' }], max_tokens: 10 }),
        });
        httpStatus = resp.status;
        try { responseBody = JSON.stringify(await resp.json()); } catch { responseBody = await resp.text(); }
        if (resp.ok) {
            showSettingsStatus('✅ 连接成功！API工作正常！', 'success');
            updateChatWelcome();
            return;
        }
    } catch (err) {
        if (err instanceof TypeError && (err.message.includes('Failed to fetch') || err.message.includes('NetworkError'))) {
            corsError = true;
        } else {
            showSettingsStatus(`❌ 网络错误：${err.message}`, 'error');
            return;
        }
    }

    if (corsError) {
        showSettingsStatus(
            '🔒 CORS跨域拦截！\n\n浏览器阻止了API请求。\n\n📌 解决：\n① 确认CORS Unblock插件已"启用"\n② 刷新页面后重试\n③ 按F12看Console红色报错', 'error');
        return;
    }

    if (httpStatus === 401 || httpStatus === 403) {
        let diag = `❌ 认证失败 (HTTP ${httpStatus})\n服务器返回：${responseBody}\n\n`;
        if (baseUrl.includes('xf-yun')) {
            diag += '⭐ 星火API诊断：\n① console.xfyun.cn → 我的应用\n② 确认已"领取"Spark Lite免费额度\n③ 复制【APIPassword】（不是AppID！不是APISecret！）\n④ 粘贴时检查前后无空格';
        }
        showSettingsStatus(diag, 'error');
        return;
    }

    showSettingsStatus(`❌ API返回错误 (HTTP ${httpStatus})\n${responseBody}`, 'error');
}

function showSettingsStatus(message, type) {
    const status = document.getElementById('settingsStatus');
    status.textContent = message;
    status.className = `settings-status show ${type || 'show'}`;
}

// 配置导出/导入（解决 file:// 和 http://localhost 配置不同步的问题）
function exportConfig() {
    const config = getApiConfig();
    const exportData = {
        baseUrl: config.baseUrl,
        apiKey: config.apiKey,
        model: config.model,
        corsProxy: config.corsProxy || '',
        exportedAt: new Date().toISOString(),
    };
    const json = JSON.stringify(exportData, null, 2);

    // 方式1：复制到剪贴板
    navigator.clipboard.writeText(json).then(() => {
        showSettingsStatus('✅ 配置已复制到剪贴板！\n\n现在切换到另一种打开方式 → 打开设置 → 点击"导入配置"即可同步。', 'success');
    }).catch(() => {
        // 方式2：如果剪贴板不可用，创建下载
        const blob = new Blob([json], { type: 'application/json' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = 'campus-ai-config.json';
        a.click();
        showSettingsStatus('✅ 配置文件已下载！\n\n切换到另一种打开方式 → 打开设置 → 点击"导入配置"选择文件即可。', 'success');
    });
}

function importConfig() {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = '.json';
    input.onchange = async (e) => {
        const file = e.target.files[0];
        if (!file) return;

        try {
            const text = await file.text();
            const data = JSON.parse(text);

            if (data.apiKey) {
                document.getElementById('apiBaseUrl').value = data.baseUrl || DEFAULT_CONFIG.baseUrl;
                document.getElementById('apiKey').value = data.apiKey;
                document.getElementById('apiModel').value = data.model || DEFAULT_CONFIG.model;
                if (data.corsProxy && document.getElementById('corsProxy')) {
                    document.getElementById('corsProxy').value = data.corsProxy;
                }
                showSettingsStatus('✅ 配置已导入！点击上方"保存设置"生效。', 'success');
            } else {
                // 尝试粘贴模式
                const pasted = prompt('请粘贴之前导出的配置内容（JSON格式）：');
                if (pasted) {
                    const data = JSON.parse(pasted);
                    document.getElementById('apiBaseUrl').value = data.baseUrl || DEFAULT_CONFIG.baseUrl;
                    document.getElementById('apiKey').value = data.apiKey;
                    document.getElementById('apiModel').value = data.model || DEFAULT_CONFIG.model;
                    if (data.corsProxy && document.getElementById('corsProxy')) {
                        document.getElementById('corsProxy').value = data.corsProxy;
                    }
                    showSettingsStatus('✅ 配置已导入！点击上方"保存设置"生效。', 'success');
                }
            }
        } catch (err) {
            showSettingsStatus('❌ 导入失败：文件格式不正确。请确保是之前导出的 .json 配置文件。', 'error');
        }
    };
    input.click();
}

function applyPreset(type) {
    const presets = {
        spark: { baseUrl: 'https://spark-api-open.xf-yun.com/v1', model: 'lite' },
        spark_pro: { baseUrl: 'https://spark-api-open.xf-yun.com/v1', model: 'generalv3' },
        spark_ultra: { baseUrl: 'https://spark-api-open.xf-yun.com/v1', model: '4.0Ultra' },
        deepseek: { baseUrl: 'https://api.deepseek.com/v1', model: 'deepseek-chat' },
        zhipu: { baseUrl: 'https://open.bigmodel.cn/api/paas/v4', model: 'glm-4-flash' },
        qwen: { baseUrl: 'https://dashscope.aliyuncs.com/compatible-mode/v1', model: 'qwen-turbo' },
        siliconflow: { baseUrl: 'https://api.siliconflow.cn/v1', model: 'deepseek-ai/DeepSeek-V3' },
    };
    const preset = presets[type];
    if (preset) {
        document.getElementById('apiBaseUrl').value = preset.baseUrl;
        document.getElementById('apiModel').value = preset.model;
        showSettingsStatus(`✅ 已填入配置，请填写API Key后保存`, 'success');
    }
}

// ==================== 全局状态 ====================

const AppState = { currentModule: 'chat', isProcessing: false };
let chatConversationHistory = [];

// ==================== 模块切换 ====================

function switchModule(moduleName) {
    AppState.currentModule = moduleName;
    document.querySelectorAll('.nav-item').forEach(item => {
        item.classList.toggle('active', item.dataset.module === moduleName);
    });
    document.querySelectorAll('.module').forEach(mod => {
        mod.classList.toggle('active', mod.id === `module-${moduleName}`);
    });
    const sidebar = document.getElementById('sidebar');
    const overlay = document.getElementById('overlay');
    if (sidebar.classList.contains('open')) { sidebar.classList.remove('open'); overlay.classList.remove('open'); }
    setTimeout(() => { if (moduleName === 'chat') document.getElementById('chatInput')?.focus(); }, 100);
}

function toggleSidebar() {
    document.getElementById('sidebar').classList.toggle('open');
    document.getElementById('overlay').classList.toggle('open');
}

// ==================== 学生登录 ====================

function showStudentLogin() {
    const panel = document.getElementById('studentLoginPanel');
    panel.style.display = panel.style.display === 'block' ? 'none' : 'block';
    document.getElementById('loginError').textContent = '';
    if (StudentAuth.isLoggedIn) updateStudentInfoDisplay();
}

// 登录/注册切换
function switchLoginTab(tab) {
    document.querySelectorAll('.login-tab').forEach(t => t.classList.remove('active'));
    document.querySelectorAll('.login-form').forEach(f => f.classList.remove('active'));
    document.querySelector(`.login-tab:nth-child(${tab === 'login' ? '1' : '2'})`).classList.add('active');
    document.getElementById(tab === 'login' ? 'loginForm' : 'registerForm').classList.add('active');
    document.getElementById('loginError').textContent = '';
}

// 新用户注册
function studentRegister() {
    const info = {
        studentId: document.getElementById('regStudentId').value.trim(),
        password: document.getElementById('regPassword').value.trim(),
        name: document.getElementById('regName').value.trim(),
        college: document.getElementById('regCollege').value.trim(),
        major: document.getElementById('regMajor').value.trim(),
        grade: document.getElementById('regGrade').value.trim(),
        className: document.getElementById('regClass').value.trim(),
    };

    if (!info.studentId || !info.password) {
        document.getElementById('loginError').textContent = '学号和密码为必填项';
        return;
    }

    const result = StudentAuth.register(info);
    console.log('注册：', info.studentId, '结果：', result.success ? '成功' : result.error);

    if (result.success) {
        document.getElementById('loginError').textContent = '';
        updateStudentInfoDisplay();
        document.getElementById('studentLoginPanel').style.display = 'none';
        addChatMessage('bot', `✅ 注册成功！欢迎你，${StudentAuth.studentInfo.name}同学！\n\n你的信息：\n• 学号：${StudentAuth.studentInfo.studentId}\n• 学院：${StudentAuth.studentInfo.college}\n• 专业：${StudentAuth.studentInfo.major}\n\n现在可以查课表、看考试安排了！\n\n💡 提示：你的课程表和考试信息目前为空，可以在"编辑课表"中添加。`);
        updateChatWelcome();
    } else {
        document.getElementById('loginError').textContent = result.error;
    }
}

// 登录
function studentLogin() {
    const studentId = document.getElementById('studentIdInput').value.trim();
    const password = document.getElementById('studentPasswordInput').value.trim();

    if (!studentId || !password) {
        document.getElementById('loginError').textContent = '请输入学号和密码';
        return;
    }

    const result = StudentAuth.login(studentId, password);
    console.log('登录：', studentId, '结果：', result.success ? '成功' : result.error);

    if (result.success) {
        document.getElementById('loginError').textContent = '';
        updateStudentInfoDisplay();
        document.getElementById('studentLoginPanel').style.display = 'none';
        const typeText = result.registerType === 'real' ? '(真实账户)' : '(演示账户)';
        addChatMessage('bot', `✅ 登录成功！欢迎你，${StudentAuth.studentInfo.name}同学！${typeText}\n\n我是你的专属校园助手，现在可以帮你：\n• 📅 查询课程表\n• 📝 查看考试安排\n• 🏫 了解学院和专业信息\n• 💼 简历优化和活动策划\n\n直接输入"看课表""考试安排""我们学院"等即可！`);
        updateChatWelcome();
    } else {
        document.getElementById('loginError').textContent = result.error;
    }
}

function studentLogout() {
    StudentAuth.logout();
    updateStudentInfoDisplay();
    updateChatWelcome();
    addChatMessage('bot', '👋 已退出登录。如需查询个人课表和考试信息，请重新登录。');
}

function updateStudentInfoDisplay() {
    const infoDiv = document.getElementById('studentInfoDisplay');
    const loginBtn = document.getElementById('studentLoginBtn');

    if (StudentAuth.isLoggedIn && StudentAuth.studentInfo) {
        const s = StudentAuth.studentInfo;
        infoDiv.style.display = 'block';
        infoDiv.innerHTML = `
            <div class="student-card">
                <div class="student-avatar">👤</div>
                <div class="student-detail">
                    <strong>${s.name}</strong>
                    <span>${s.studentId}</span>
                    <span>${s.college} · ${s.major}</span>
                    <span>${s.grade} · ${s.class}</span>
                </div>
                <button class="logout-btn" onclick="studentLogout()">退出</button>
            </div>
        `;
        if (loginBtn) loginBtn.style.display = 'none';
    } else {
        infoDiv.style.display = 'none';
        infoDiv.innerHTML = '';
        if (loginBtn) loginBtn.style.display = 'block';
    }
}

// ==================== 课程表展示 ====================

function showCourseSchedule() {
    if (!StudentAuth.isLoggedIn) {
        addChatMessage('bot', '⚠️ 请先登录后再查看课程表。点击左侧"🔑 学生登录"按钮。\n\n💡 演示账号：学号 20240101001，密码 123456');
        return;
    }

    const schedule = StudentAuth.courseSchedule;
    if (!schedule || schedule.length === 0) {
        addChatMessage('bot', '📅 暂未获取到你的课程表信息，请联系辅导员确认。');
        return;
    }

    let content = `## 📅 ${StudentAuth.studentInfo.name}的课程表\n\n`;
    content += `<div class="schedule-table">`;
    for (const day of schedule) {
        content += `<div class="schedule-day"><h4>${day.day}</h4>`;
        if (day.courses.length === 0) {
            content += '<div class="schedule-empty">当日无课</div>';
        } else {
            for (const c of day.courses) {
                content += `<div class="schedule-course">
                    <div class="course-time">${c.time}</div>
                    <div class="course-name">${c.name}</div>
                    <div class="course-info">👨‍🏫 ${c.teacher} | 🏫 ${c.room} | 📅 ${c.week}</div>
                </div>`;
            }
        }
        content += '</div>';
    }
    content += '</div>';

    addChatMessage('bot', content);
}

function showExamSchedule() {
    if (!StudentAuth.isLoggedIn) {
        addChatMessage('bot', '⚠️ 请先登录后再查看考试安排。点击左侧"🔑 学生登录"按钮。\n\n💡 演示账号：学号 20240101001，密码 123456');
        return;
    }

    const exams = StudentAuth.examSchedule;
    if (!exams || exams.length === 0) {
        addChatMessage('bot', '📝 暂无考试安排信息。');
        return;
    }

    let content = `## 📝 ${StudentAuth.studentInfo.name}的考试安排\n\n`;
    content += `<div class="exam-list">`;
    for (const e of exams) {
        content += `<div class="exam-item">
            <div class="exam-name">${e.name}</div>
            <div class="exam-info">📅 ${e.date} | ⏰ ${e.time} | 🏫 ${e.room} | 📋 ${e.type}</div>
        </div>`;
    }
    content += '</div>';
    content += '\n\n💡 考前提示：提前确认考场位置，带好学生证和文具！';

    addChatMessage('bot', content);
}

// ==================== 模块1：AI智能问答（增强版：Web搜索+学校知识库+学生信息） ====================

function updateChatWelcome() {
    const welcomeMsg = document.querySelector('#chatMessages .message:first-child .message-text');
    if (!welcomeMsg) return;

    const hasApi = hasApiKey();
    const isStudent = StudentAuth.isLoggedIn;

    // 主欢迎语始终保持一致，不受状态影响
    let html = '<p>你好！我是<strong>重庆财经学院校园AI百事通</strong>！🎓</p>';

    // 状态栏：精简为一行小字，不影响整体画面
    const statusParts = [];
    if (hasApi) {
        statusParts.push('<span style="color:#10B981;">🟢 AI在线</span>');
    } else {
        statusParts.push('<span style="color:#9CA3AF;">⚪ AI未配置</span>');
    }
    if (isStudent) {
        statusParts.push(`<span style="color:#10B981;">🟢 已登录：${StudentAuth.studentInfo.name}</span>`);
    }
    html += `<p style="font-size:0.75rem;margin:4px 0;">${statusParts.join(' &nbsp;|&nbsp; ')}</p>`;

    html += `
        <p>我可以帮你：</p>
        <ul>
            <li>🌐 <strong>搜索学校信息</strong>：官网通知、学院专业、招生就业等</li>
            <li>📅 <strong>查询个人课表</strong>：登录后可查看本学期课程安排</li>
            <li>📝 <strong>考试安排</strong>：登录后可查看期末考试时间和考场</li>
            <li>📖 <strong>学习问题</strong>：课程规划、复习方法、论文写作</li>
            <li>🏫 <strong>校园生活</strong>：设施使用、活动信息、日常服务</li>
        </ul>
        <p>直接输入问题，或点击左侧快捷按钮。涉及学校信息的我会联网搜索！</p>
    `;

    welcomeMsg.innerHTML = html;
}

function sendMessage() {
    const input = document.getElementById('chatInput');
    const question = input.value.trim();
    if (!question || AppState.isProcessing) return;

    input.value = '';
    input.style.height = 'auto';
    addChatMessage('user', question);

    if (hasApiKey()) {
        sendMessageWithAI(question);
    } else {
        sendMessageWithFallback(question);
    }
}

async function sendMessageWithAI(question) {
    AppState.isProcessing = true;
    const typingMsg = addTypingIndicator();

    // 检查是否触发了特定功能
    const q = question.toLowerCase();

    // 触发课程表查询
    if (q.includes('课表') || q.includes('课程') || q.includes('上课')) {
        typingMsg.remove();
        AppState.isProcessing = false;
        showCourseSchedule();
        return;
    }

    // 触发考试查询
    if (q.includes('考试') || q.includes('期末') || q.includes('考场')) {
        typingMsg.remove();
        AppState.isProcessing = false;
        showExamSchedule();
        return;
    }

    // 触发个人信息查询
    if ((q.includes('我') && (q.includes('专业') || q.includes('学院') || q.includes('班级'))) ||
        q.includes('辅导员') || q.includes('绩点') || q.includes('成绩')) {
        if (!StudentAuth.isLoggedIn) {
            typingMsg.remove();
            AppState.isProcessing = false;
            addChatMessage('bot', '⚠️ 查询个人信息需要先登录。\n\n请点击左侧"🔑 学生登录"按钮，输入你的学号和公众号密码。\n\n💡 演示账号：学号 20240101001，密码 123456');
            return;
        }
    }

    // === 核心：联网搜索学校信息 ===
    let searchResults = null;
    const schoolKeywords = ['重庆财经学院', '重财', '学校', '学院', '专业', '校区',
        '招生', '录取', '分数线', '学费', '宿舍', '食堂', '图书馆', '教师', '教授',
        '官网', '通知', '公告', '新闻', '活动', '社团', '就业', '考研'];

    const needsSearch = schoolKeywords.some(kw => q.includes(kw)) ||
        q.includes('?') || q.includes('？');

    if (needsSearch) {
        // 并行：本地知识库 + 网页搜索
        try {
            const localResults = SchoolKB.search(question);
            let searchQuery = question;
            if (!searchQuery.includes('重庆财经学院') && !searchQuery.includes('重财')) {
                searchQuery = `重庆财经学院 ${searchQuery}`;
            }

            searchResults = await WebSearch.search(searchQuery, { maxResults: 5 });

            // 合并结果
            if (localResults.length > 0) {
                searchResults = [
                    ...localResults.map(r => ({
                        title: r.title,
                        snippet: r.content,
                        url: SchoolKB.basic.website,
                        source: '学校知识库',
                        type: 'local',
                    })),
                    ...searchResults,
                ];
            }
        } catch (err) {
            console.warn('搜索出错:', err);
        }
    }

    // 构建消息
    const systemPrompt = buildSystemPrompt();
    let userMessage = question;

    if (searchResults && searchResults.length > 0) {
        userMessage = `【用户问题】\n${question}\n\n【联网搜索结果（请基于这些信息回答）】\n${WebSearch.formatResults(searchResults)}\n\n请基于以上搜索结果，用结构化的方式回答用户问题。搜索结果中有链接的务必附上链接。如果搜索结果不足以完全回答问题，请结合你的知识补充。`;
    }

    chatConversationHistory.push({ role: 'user', content: userMessage });
    if (chatConversationHistory.length > 20) chatConversationHistory = chatConversationHistory.slice(-20);

    const messages = [
        { role: 'system', content: systemPrompt },
        ...chatConversationHistory,
    ];

    try {
        const response = await callAI(messages, { temperature: 0.8, maxTokens: 2000 });
        typingMsg.remove();
        chatConversationHistory.push({ role: 'assistant', content: response });

        // 在回复末尾添加搜索来源
        let finalResponse = response;
        if (searchResults && searchResults.length > 0) {
            const sources = searchResults.filter(r => r.url && r.type !== 'fallback').slice(0, 3);
            if (sources.length > 0) {
                finalResponse += '\n\n---\n📎 *以上信息参考自：*';
                sources.forEach((s, i) => {
                    finalResponse += `\n${i+1}. [${s.title}](${s.url})`;
                    if (s.source && s.source !== 'DuckDuckGo') finalResponse += ` *(来源：${s.source})*`;
                });
            }
        }

        addChatMessage('bot', finalResponse);
    } catch (err) {
        typingMsg.remove();
        if (err.message === 'NO_API_KEY') {
            chatConversationHistory.pop();
            sendMessageWithFallback(question);
            return;
        }
        addChatMessage('bot', `❌ ${err.message}`);
        chatConversationHistory.pop();
    }

    AppState.isProcessing = false;
}

function sendMessageWithFallback(question) {
    AppState.isProcessing = true;
    const typingMsg = addTypingIndicator();

    // 先查学校知识库
    const localResults = SchoolKB.search(question);
    const q = question.toLowerCase();

    const delay = 500 + Math.random() * 500;
    setTimeout(async () => {
        typingMsg.remove();

        // 尝试联网搜索（即使没有AI也能搜索）
        let searchInfo = '';
        if (q.includes('重庆财经') || q.includes('重财') || q.includes('学校') || q.includes('学院') || q.includes('官网')) {
            try {
                const results = await WebSearch.search(`重庆财经学院 ${question}`, { maxResults: 3 });
                if (results.length > 0) {
                    searchInfo = '\n\n---\n🌐 联网搜索结果：\n' + WebSearch.formatResults(results.slice(0, 3));
                }
            } catch {}
        }

        if (localResults.length > 0) {
            let content = '📚 *学校知识库*\n\n';
            for (const r of localResults) {
                content += `**${r.title}** (${r.type})\n${r.content}\n\n`;
            }
            addChatMessage('bot', content + searchInfo);
        } else {
            const match = findFallbackResponse(question);
            addChatMessage('bot', match + searchInfo);
        }

        AppState.isProcessing = false;
    }, delay);
}

function askQuickQuestion(question) {
    document.getElementById('chatInput').value = question;
    sendMessage();
}

// ==================== 离线知识库 ====================

const campusKnowledgeBase = {
    library: {
        keywords: ['图书馆', '借书', '座位', '自习', '图书'],
        response: `🏫 **重财图书馆**\n\n📖 开放时间：周一至周五 8:00-22:00，周末 9:00-21:00\n💺 座位预约：通过图书馆公众号预约\n📚 馆藏：纸质图书约80万册，电子图书约100万册\n🔗 官网：https://lib.cqrz.edu.cn`,
    },
    study: {
        keywords: ['学习', '复习', '考试', '方法', 'GPA', '论文'],
        response: `📝 **学习建议**\n\n• 费曼学习法：把知识讲给别人听\n• 考前4周开始系统复习\n• 论文查重使用知网/维普\n• 图书馆有考研自习专区\n• 教务系统：https://jwgl.cqrz.edu.cn`,
    },
    clubs: {
        keywords: ['社团', '协会', '活动', '招新'],
        response: `🎭 **社团活动**\n\n重庆财经学院有丰富的社团：学术科技类、文化艺术类、体育竞技类、志愿服务类、创新创业类等。每年9月开学季有"百团大战"招新活动。`,
    },
    planning: {
        keywords: ['规划', '大学', '新生', '方向', '迷茫'],
        response: `🎯 **大学规划建议**\n\n• 大一：适应大学生活，打好基础\n• 大二：深入专业课程，考证\n• 大三：确定考研/就业方向，实习\n• 大四：秋招/考研，毕业设计\n\n💡 咨询辅导员或就业指导中心获取个性化建议。`,
    },
    career: {
        keywords: ['就业', '工作', '实习', '面试', '简历', '招聘'],
        response: `💼 **就业发展**\n\n• 秋招：9月-11月（规模最大）\n• 春招：3月-5月（补录）\n• 学校就业网：https://jy.cqrz.edu.cn\n• 就业指导中心：行政楼1楼`,
    },
    campusLife: {
        keywords: ['食堂', '宿舍', '快递', '校园卡', '网络'],
        response: `🏠 **校园生活**\n\n🍽️ 食堂：第一食堂(A区)、第二食堂(C区)\n🏠 宿舍：标准四人间/六人间，独立卫浴、空调\n📦 快递：校内菜鸟驿站\n💳 校园卡：支付宝/微信可充值\n🏥 校医院：门诊8:00-17:30`,
    },
    scholarship: {
        keywords: ['奖学金', '助学金', '补助', '资助'],
        response: `💰 **奖学金**\n\n• 国家奖学金：8000元/年\n• 国家励志奖学金：5000元/年\n• 校级优秀学生奖学金\n• 单项奖学金\n\n📅 每年9-10月评选，关注学院通知。`,
    },
};

function findFallbackResponse(question) {
    const q = question.toLowerCase();
    let bestMatch = null, bestScore = 0;
    for (const [key, entry] of Object.entries(campusKnowledgeBase)) {
        let score = 0;
        for (const kw of entry.keywords) { if (q.includes(kw)) score += kw.length; }
        if (score > bestScore) { bestScore = score; bestMatch = entry; }
    }

    // 尝试学校知识库
    const schoolResults = SchoolKB.search(question);
    if (schoolResults.length > 0) {
        let content = '📚 *学校知识库*\n\n';
        for (const r of schoolResults) {
            content += `**${r.title}**\n${r.content}\n\n`;
        }
        return content + '⚠️ *离线模式 — 配置API Key可获得更智能的回答*';
    }

    if (bestMatch) return bestMatch.response + '\n\n⚠️ *离线模式*';
    return `关于"${question}"，建议：\n• 访问学校官网 https://www.cqrz.edu.cn\n• 或配置API Key获得AI智能回答\n• 试试输入"图书馆""食堂""社团"等关键词`;
}

// ==================== 聊天界面 ====================

function addChatMessage(type, content) {
    const container = document.getElementById('chatMessages');
    const msgDiv = document.createElement('div');
    msgDiv.className = `message ${type}`;
    const avatar = type === 'user' ? '👤' : '🤖';
    msgDiv.innerHTML = `
        <div class="message-avatar">${avatar}</div>
        <div class="message-content"><div class="message-text">${formatMessage(content)}</div></div>
    `;
    container.appendChild(msgDiv);
    container.scrollTop = container.scrollHeight;
    return msgDiv;
}

function addTypingIndicator() {
    const container = document.getElementById('chatMessages');
    const div = document.createElement('div');
    div.className = 'message bot';
    div.innerHTML = `<div class="message-avatar">🤖</div><div class="message-content"><div class="typing-indicator"><span></span><span></span><span></span></div></div>`;
    container.appendChild(div);
    container.scrollTop = container.scrollHeight;
    return div;
}

function formatMessage(text) {
    text = text.replace(/\*\*(.*?)\*\*/g, '<strong>$1</strong>');
    text = text.replace(/^### (.*$)/gm, '<h4 style="margin:12px 0 6px;color:#4F46E5;">$1</h4>');
    text = text.replace(/^## (.*$)/gm, '<h3 style="margin:14px 0 8px;color:#3730A3;">$1</h3>');
    text = text.replace(/\[(.*?)\]\((.*?)\)/g, '<a href="$2" target="_blank" style="color:#4F46E5;">$1</a>');
    text = text.replace(/\n/g, '<br>');
    return text;
}

function handleChatKeydown(event) {
    if (event.key === 'Enter' && !event.shiftKey) { event.preventDefault(); sendMessage(); }
}

// ==================== 模块2：学习资料生成器 ====================

async function generateStudyMaterial() {
    const subject = document.getElementById('studySubject').value.trim();
    const chapter = document.getElementById('studyChapter').value.trim();
    const type = document.getElementById('studyType').value;
    const level = document.getElementById('studyLevel').value;

    if (!subject) { showToast('请输入课程/主题名称'); return; }
    if (AppState.isProcessing) return;
    AppState.isProcessing = true;

    const output = document.getElementById('studyOutput');
    output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">🤔</div><h3>AI正在生成学习资料……</h3></div>`;

    const levelMap = { beginner: '入门基础', intermediate: '进阶提高', advanced: '高级深入' };
    const typeMap = { all: '综合资料包', cards: '知识卡片', outline: '复习提纲', summary: '重点总结', exercises: '练习题集' };
    const chapterText = chapter ? ` - ${chapter}` : '';

    try {
        if (hasApiKey()) {
            const prompt = `请为"${subject}${chapterText}"生成学习资料。资料类型：${typeMap[type]}，难度：${levelMap[level]}。请用Markdown格式，结构清晰，包含实例。`;
            const sysPrompt = '你是重庆财经学院的学习辅导专家，擅长生成高质量学习资料。请使用Markdown格式，包含知识要点、实例、练习题。';
            const response = await callAI([
                { role: 'system', content: sysPrompt },
                { role: 'user', content: prompt }
            ], { temperature: 0.7, maxTokens: 2500 });

            output.innerHTML = `
                <div class="study-result">
                    <div class="study-result-header">
                        <h2>📚 ${subject}${chapterText} 学习资料</h2>
                        <div class="meta">难度：${levelMap[level]} | 🤖 AI生成</div>
                    </div>
                    <div class="study-result-body">${formatMessage(response)}</div>
                </div>`;
        } else {
            throw new Error('NO_API_KEY');
        }
    } catch (err) {
        if (err.message === 'NO_API_KEY') {
            await new Promise(r => setTimeout(r, 500));
            output.innerHTML = buildStudyMaterialFallback(subject, chapter, type, level);
        } else {
            output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">❌</div><h3>生成失败</h3><p>${err.message}</p></div>`;
        }
    }
    AppState.isProcessing = false;
}

function buildStudyMaterialFallback(subject, chapter, type, level) {
    const levelLabel = { beginner: '入门基础', intermediate: '进阶提高', advanced: '高级深入' }[level];
    const typeMap = { all: '综合资料包', cards: '知识卡片', outline: '复习提纲', summary: '重点总结', exercises: '练习题集' };
    let html = `<div class="study-result"><div class="study-result-header"><h2>📚 ${subject}${chapter ? ' - ' + chapter : ''} 学习资料</h2><div class="meta">难度：${levelLabel} | ⚠️ 离线模式</div></div><div class="study-result-body">`;
    html += `<div class="knowledge-card"><h4>📌 核心概念</h4><ul><li><strong>${subject}的定义与范畴</strong></li><li><strong>基本术语与核心理论</strong></li><li><strong>应用场景与实例</strong></li></ul></div>`;
    html += `<div class="knowledge-card"><h4>📋 复习提纲</h4><ul><li>第一部分：基础概念</li><li>第二部分：核心理论</li><li>第三部分：方法应用</li><li>第四部分：综合提升</li></ul></div>`;
    html += `<div class="knowledge-card"><h4>✍️ 练习题</h4><p>① 简述${subject}的核心定义及应用价值</p><p>② 比较${subject}中常用的方法</p><p>③ 结合实例说明${subject}的关键应用</p></div>`;
    html += `<p style="color:#F59E0B;margin-top:12px;">⚠️ 离线模式 — 配置API Key获得AI生成的详细资料</p>`;
    html += '</div></div>';
    return html;
}

function toggleAnswer(answerId, btn) {
    const answer = document.getElementById(answerId);
    const isShowing = answer.classList.toggle('show');
    btn.textContent = isShowing ? '🙈 隐藏' : '👀 查看';
}

// ==================== 模块3：简历优化助手 ====================

function switchResumeTab(tab) {
    document.querySelectorAll('.resume-tab').forEach(t => t.classList.remove('active'));
    document.querySelectorAll('.resume-panel').forEach(p => p.classList.remove('active'));
    document.querySelector(`.resume-tab:nth-child(${tab === 'draft' ? '1' : '2'})`).classList.add('active');
    document.getElementById(`resume-panel-${tab}`).classList.add('active');
}

async function optimizeResume() {
    const draft = document.getElementById('resumeDraft').value.trim();
    const target = document.getElementById('resumeTarget').value.trim();
    if (!draft) { showToast('请粘贴简历草稿'); return; }
    if (AppState.isProcessing) return;
    await doResumeOptimization(draft, target);
}

async function optimizeResumeGuided() {
    const edu = document.getElementById('guided-edu').value.trim();
    const exp = document.getElementById('guided-exp').value.trim();
    const skills = document.getElementById('guided-skills').value.trim();
    const awards = document.getElementById('guided-awards').value.trim();
    const target = document.getElementById('guided-target').value.trim();
    if (!edu && !exp && !skills) { showToast('请至少填写一项'); return; }
    if (AppState.isProcessing) return;
    const draft = [edu && `教育背景：${edu}`, exp && `经历：${exp}`, skills && `技能：${skills}`, awards && `获奖：${awards}`].filter(Boolean).join('\n');
    await doResumeOptimization(draft, target);
}

async function doResumeOptimization(draft, target) {
    AppState.isProcessing = true;
    const output = document.getElementById('resumeOutput');
    output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">🤔</div><h3>AI正在分析……</h3></div>`;

    try {
        if (hasApiKey()) {
            const prompt = `请优化以下简历${target ? '（目标：' + target + '）' : ''}：\n${draft}\n\n请给出评分、逐条优化建议（含对比）、和完整优化版。`;
            const response = await callAI([
                { role: 'system', content: '你是资深HR和简历优化专家，帮助重庆财经学院学生优化求职简历。' },
                { role: 'user', content: prompt }
            ], { temperature: 0.6, maxTokens: 2500 });
            output.innerHTML = `<div class="resume-result"><div class="resume-result-header"><h2>📝 AI简历优化报告</h2></div><div class="resume-result-body">${formatMessage(response)}</div></div>`;
        } else {
            throw new Error('NO_API_KEY');
        }
    } catch (err) {
        if (err.message === 'NO_API_KEY') {
            output.innerHTML = buildResumeFallback(draft, target);
        } else {
            output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">❌</div><h3>优化失败</h3><p>${err.message}</p></div>`;
        }
    }
    AppState.isProcessing = false;
}

function buildResumeFallback(draft, target) {
    return `<div class="resume-result"><div class="resume-result-header"><h2>📝 简历优化报告（⚠️ 离线模式）</h2></div><div class="resume-result-body"><p style="background:#FFFBEB;padding:10px;border-radius:8px;">⚠️ 建议配置API Key获得真正专业的简历优化！</p><h3>🔍 通用建议</h3><div class="improvement-item"><div style="font-weight:600;">建议1：使用动词开头</div><div class="original">❌ 参与过XX项目</div><div class="improved">✅ 主导/负责XX项目，完成XX功能</div><div class="reason">💡 动词开头更有力量感</div></div><div class="improvement-item"><div style="font-weight:600;">建议2：数据量化</div><div class="original">❌ 提高了效率</div><div class="improved">✅ 效率提升了30%</div><div class="reason">💡 数据是最有力的证明</div></div></div></div>`;
}

// ==================== 模块4：活动策划助手 ====================

async function generateEventPlan() {
    const name = document.getElementById('eventName').value.trim();
    const people = document.getElementById('eventPeople').value.trim();
    const budget = document.getElementById('eventBudget').value.trim();
    const desc = document.getElementById('eventDesc').value.trim();
    const duration = document.getElementById('eventDuration').value;
    const venue = document.getElementById('eventVenue').value;
    if (!name) { showToast('请输入活动名称'); return; }
    if (AppState.isProcessing) return;
    AppState.isProcessing = true;

    const durationMap = { '1h': '1小时', '2h': '2小时', '3h': '3小时', 'day': '全天' };
    const venueMap = { indoor: '室内', outdoor: '室外', online: '线上', hybrid: '室内+室外' };
    const output = document.getElementById('eventOutput');
    output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">🤔</div><h3>AI正在策划……</h3></div>`;

    try {
        if (hasApiKey()) {
            const prompt = `请为"${name}"生成活动策划方案。人数：${people || '未定'}，预算：${budget || '未定'}元，时长：${durationMap[duration]}，场地：${venueMap[venue]}。${desc ? '补充：' + desc : ''}\n请含时间线、物资清单、风险预案、宣传文案。`;
            const response = await callAI([
                { role: 'system', content: '你是重庆财经学院校园活动策划专家，擅长设计有趣、可执行的活动方案。' },
                { role: 'user', content: prompt }
            ], { temperature: 0.8, maxTokens: 2500 });
            output.innerHTML = `<div class="event-result"><div class="event-result-header"><h2>🎯 ${name} — AI策划方案</h2><div>${people || 'XX'}人 | ${budget || '待定'}元 | ${durationMap[duration]} | ${venueMap[venue]}</div></div><div class="event-result-body">${formatMessage(response)}</div></div>`;
        } else {
            throw new Error('NO_API_KEY');
        }
    } catch (err) {
        if (err.message === 'NO_API_KEY') {
            output.innerHTML = buildEventFallback(name, people, budget, desc, duration, venue);
        } else {
            output.innerHTML = `<div class="output-placeholder"><div class="placeholder-icon">❌</div><h3>生成失败</h3><p>${err.message}</p></div>`;
        }
    }
    AppState.isProcessing = false;
}

function buildEventFallback(name, people, budget, desc, duration, venue) {
    const durationMap = { '1h': '1小时', '2h': '2小时', '3h': '3小时', 'day': '全天' };
    const venueMap = { indoor: '室内', outdoor: '室外', online: '线上', hybrid: '室内+室外' };
    const timeline = [
        { time: '0:00-0:10', content: '🎤 签到暖场' },
        { time: '0:10-0:20', content: '👋 开场破冰' },
        { time: '0:20-1:00', content: '🎯 核心环节' },
        { time: '1:00-1:20', content: '☕ 中场休息' },
        { time: '1:20-1:50', content: '👥 互动实践' },
        { time: '1:50-2:00', content: '📸 总结颁奖' },
    ];
    return `<div class="event-result"><div class="event-result-header"><h2>🎯 ${name}（⚠️ 离线模式）</h2><div>${people || 'XX'}人 | ${budget || '待定'}元 | ${durationMap[duration]} | ${venueMap[venue]}</div></div><div class="event-result-body"><div class="event-section"><h3>⏱ 流程</h3>${timeline.map(t => `<div class="timeline-item"><div class="timeline-time">${t.time}</div><div class="timeline-content">${t.content}</div></div>`).join('')}</div><div class="event-section"><h3>📦 物资</h3><div class="material-list"><div class="material-item">📋 签到表 ×2</div><div class="material-item">🎤 麦克风 ×2</div><div class="material-item">🍬 茶歇 ×${people ? Math.ceil(parseInt(people)*0.5) : 15}</div><div class="material-item">🎁 奖品 ×5</div></div></div><p style="color:#F59E0B;">⚠️ 离线模式 — 配置API Key获得完整策划方案</p></div></div>`;
}

// ==================== 通用工具 ====================

function showToast(message) {
    const existing = document.querySelector('.toast');
    if (existing) existing.remove();
    const toast = document.createElement('div');
    toast.className = 'toast';
    toast.textContent = message;
    toast.style.cssText = 'position:fixed;top:80px;left:50%;transform:translateX(-50%);background:#EF4444;color:white;padding:10px 24px;border-radius:8px;font-size:0.9rem;z-index:9999;';
    document.body.appendChild(toast);
    setTimeout(() => { toast.style.opacity = '0'; toast.style.transition = 'opacity 0.3s'; setTimeout(() => toast.remove(), 300); }, 2500);
}

// ==================== 初始化 ====================

document.addEventListener('DOMContentLoaded', () => {
    switchModule('chat');
    updateApiStatusDot();

    // 尝试恢复学生登录
    StudentAuth.restore();
    updateStudentInfoDisplay();
    updateChatWelcome();

    const chatInput = document.getElementById('chatInput');
    if (chatInput) {
        chatInput.addEventListener('input', function() {
            this.style.height = 'auto';
            this.style.height = Math.min(this.scrollHeight, 120) + 'px';
        });
    }

    chatConversationHistory = [];

    const protocol = window.location.protocol;
    console.log('🎓 重庆财经学院校园AI百事通 v3.0 初始化完成！');
    console.log('📂 打开方式：' + (protocol === 'file:' ? '直接双击 (file://)' : 'Live Server (' + protocol + ')'));
    console.log('✨ 默认AI引擎：星火大模型（免费）');
    console.log('🌐 网页搜索：DuckDuckGo API（免费）');
    console.log('👤 学生登录：' + (StudentAuth.isLoggedIn ? '已登录' : '未登录'));
    if (protocol === 'file:') {
        console.log('💡 提示：file://模式下的配置与http://localhost不互通。在设置中导出配置后，可在另一模式下导入同步。');
    }
});
