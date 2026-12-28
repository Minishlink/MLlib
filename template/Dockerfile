FROM devkitpro/devkitppc:20261102 AS toolchain

# "make install" copies MLlib there, as any user
RUN mkdir -p /opt/devkitpro/MLlib && chmod 777 /opt/devkitpro/MLlib

WORKDIR /project

FROM toolchain AS mllib

# A tag, a branch or a commit
ARG MLLIB_VERSION=v1.4
ARG MLLIB_URL=https://github.com/Minishlink/MLlib.git

RUN git init -q /tmp/mllib \
 && cd /tmp/mllib \
 && git fetch -q --depth 1 "$MLLIB_URL" "$MLLIB_VERSION" \
 && git checkout -q FETCH_HEAD \
 && make \
 && make install \
 && rm -rf /tmp/mllib
