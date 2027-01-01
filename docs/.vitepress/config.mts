import { defineConfig } from 'vitepress'

const repo = 'https://github.com/neverforward/BedrockUILib'

const editLink = { pattern: `${repo}/edit/main/docs/:path` }

// GitHub Pages serves project sites under /<repo>/, so the workflow passes that
// base in; a local build or the dev server keeps '/' .
const base = process.env.DOCS_BASE || '/'

export default defineConfig({
  title: 'BedrockUILib',
  base,
  description: 'Native widgets for Minecraft Bedrock client mods',
  cleanUrls: true,
  head: [['meta', { name: 'theme-color', content: '#59A9FF' }]],

  themeConfig: {
    socialLinks: [{ icon: 'github', link: repo }],
    editLink: { ...editLink, text: 'Edit this page' },
    search: { provider: 'local' },

    nav: [
      { text: 'Guide', link: '/guide/getting-started' },
      { text: 'Components', link: '/components/' },
      { text: 'Architecture', link: '/architecture' },
    ],

    sidebar: [
      {
        text: 'Guide',
        items: [
          { text: 'Getting started', link: '/guide/getting-started' },
          { text: 'Scripting (LSE)', link: '/guide/lse', collapsed: false, items: [
            { text: 'Overview', link: '/guide/lse' },
            { text: 'Window reference', link: '/guide/lse-window' },
            { text: 'Events', link: '/guide/lse-events' },
            { text: 'Commands', link: '/guide/lse-commands' },
          ] },
          { text: 'Architecture', link: '/architecture' },
        ],
      },
      {
        text: 'Components',
        items: [
          { text: 'Overview', link: '/components/' },
          {
            text: 'Form controls',
            collapsed: false,
            items: [
              { text: 'Button', link: '/components/button' },
              { text: 'Form field', link: '/components/form-field' },
              { text: 'Input', link: '/components/input' },
              { text: 'Select', link: '/components/select' },
              { text: 'Checkbox', link: '/components/checkbox' },
              { text: 'Switch', link: '/components/switch' },
              { text: 'Slider', link: '/components/slider' },
              { text: 'Radio group', link: '/components/radio-group' },
              { text: 'ColorPicker', link: '/components/color-picker' },
            ],
          },
          {
            text: 'Display',
            collapsed: false,
            items: [
              { text: 'Text', link: '/components/text' },
              { text: 'Image', link: '/components/image' },
              { text: 'Collapse', link: '/components/collapse' },
            ],
          },
          {
            text: 'Navigation & overlays',
            collapsed: false,
            items: [
              { text: 'Router', link: '/components/router' },
              { text: 'Breadcrumb', link: '/components/breadcrumb' },
              { text: 'Link', link: '/components/link' },
              { text: 'NavMenu', link: '/components/nav-menu' },
              { text: 'MessageBox', link: '/components/message-box' },
          { text: 'Tooltip', link: '/components/tooltip' },
              { text: 'Tabs', link: '/components/tabs' },
            ],
          },
          {
            text: 'Layout & reference',
            collapsed: false,
            items: [
              { text: 'Layout', link: '/components/layout' },
              { text: 'Grid', link: '/components/grid' },
              { text: 'Table', link: '/components/table' },
              { text: 'Scroll', link: '/components/scroll' },
              { text: 'Widget base', link: '/components/widget-base' },
              { text: 'Custom widgets', link: '/components/custom-widgets' },
              { text: 'Style', link: '/components/style' },
              { text: 'Stylesheets', link: '/components/stylesheets' },
              { text: 'Spec trees', link: '/components/spec-trees' },
              { text: 'Theming', link: '/components/theming' },
              { text: 'API export', link: '/components/api-export' },
            ],
          },
        ],
      },
    ],
  },

  locales: {
    root: { label: 'English', lang: 'en-US' },
    zh: {
      label: '简体中文',
      lang: 'zh-CN',
      themeConfig: {
        editLink: { ...editLink, text: '在 GitHub 编辑此页' },
        search: { provider: 'local' },
        nav: [
          { text: '指南', link: '/zh/guide/getting-started' },
          { text: '组件', link: '/zh/components/' },
          { text: '架构', link: '/zh/architecture' },
        ],
        sidebar: [
          {
            text: '指南',
            items: [
              { text: '快速开始', link: '/zh/guide/getting-started' },
              { text: '脚本（LSE）', collapsed: false, items: [
                { text: '总览', link: '/zh/guide/lse' },
                { text: '窗口参考', link: '/zh/guide/lse-window' },
                { text: '事件', link: '/zh/guide/lse-events' },
                { text: '命令', link: '/zh/guide/lse-commands' },
              ] },
              { text: '架构', link: '/zh/architecture' },
            ],
          },
          {
            text: '组件',
            items: [
              { text: '总览', link: '/zh/components/' },
              {
                text: '表单控件',
                collapsed: false,
                items: [
                  { text: '按钮', link: '/zh/components/button' },
                  { text: '表单字段', link: '/zh/components/form-field' },
                  { text: '输入框', link: '/zh/components/input' },
                  { text: '下拉框', link: '/zh/components/select' },
                  { text: '复选框', link: '/zh/components/checkbox' },
                  { text: '开关', link: '/zh/components/switch' },
                  { text: '滑块', link: '/zh/components/slider' },
                  { text: '单选框', link: '/zh/components/radio-group' },
                  { text: '颜色选择器', link: '/zh/components/color-picker' },
                ],
              },
              {
                text: '展示',
                collapsed: false,
                items: [
                  { text: '文本', link: '/zh/components/text' },
                  { text: '图片', link: '/zh/components/image' },
                  { text: '折叠面板', link: '/zh/components/collapse' },
                ],
              },
              {
                text: '导航与浮层',
                collapsed: false,
                items: [
                  { text: '路由', link: '/zh/components/router' },
                  { text: '面包屑', link: '/zh/components/breadcrumb' },
                  { text: '链接', link: '/zh/components/link' },
                  { text: '导航菜单', link: '/zh/components/nav-menu' },
                  { text: '消息框', link: '/zh/components/message-box' },
              { text: '文字提示', link: '/zh/components/tooltip' },
                  { text: '标签页', link: '/zh/components/tabs' },
                ],
              },
              {
                text: '布局与参考',
                collapsed: false,
                items: [
                  { text: '布局', link: '/zh/components/layout' },
                  { text: '网格', link: '/zh/components/grid' },
                  { text: '表格', link: '/zh/components/table' },
                  { text: '滚动', link: '/zh/components/scroll' },
                  { text: '控件基类', link: '/zh/components/widget-base' },
                  { text: '自定义控件', link: '/zh/components/custom-widgets' },
                  { text: '样式', link: '/zh/components/style' },
                  { text: '样式表', link: '/zh/components/stylesheets' },
                  { text: 'Spec 树', link: '/zh/components/spec-trees' },
                  { text: '主题', link: '/zh/components/theming' },
                  { text: 'API 导出', link: '/zh/components/api-export' },
                ],
              },
            ],
          },
        ],
      },
    },
  },
})
